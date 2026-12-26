/* The log preferences.c keeps in the last sectors of the flash.

   There are two banks. The one in use starts with a header and goes on with
   records, one for each write, the latest of a key being its value: a
   write appends one, and nothing is erased for it. When a bank is full
   the records still in force are copied to the other, whose header, with
   the next sequence number, is written last: until then the old bank is
   the one in use. So each sector is erased once in many writes, and a power
   cut never loses what was written before.

   Every header and record has a CRC. A record half written fails it and
   ends the log; the next write moves to the other bank. */
#include <stdbool.h>
#include <string.h>
#include "prefs_log.h"

#define MAGIC   0x31465052u /* "RPF1" */
#define RECORD  0x5052
#define DELETED 0xffff

typedef struct {
  uint32_t magic, sequence, crc;
} bank_header;

/* followed by the namespace, the key and the value, and padded to 16 bytes */
typedef struct {
  uint16_t magic;
  uint16_t value_len; /* DELETED: the key has no value any more */
  uint8_t ns_len, key_len;
  uint16_t reserved;
  uint32_t crc;       /* of all of the above and the bytes that follow */
} record;

#define FIRST 16 /* where a bank's records start */

static uint32_t crc32(uint32_t crc, const void *data, size_t n) {
  const uint8_t *p = data;
  crc = ~crc;
  while (n--) {
    crc ^= *p++;
    for (int i = 0; i < 8; i++) crc = (crc >> 1) ^ (0xedb88320u & -(crc & 1));
  }
  return ~crc;
}

static uint32_t value_size(const record *r) { return r->value_len == DELETED ? 0 : r->value_len; }
static uint32_t body_size(const record *r) { return (uint32_t)r->ns_len + r->key_len + value_size(r); }
static uint32_t record_size(const record *r) { return ((uint32_t)sizeof *r + body_size(r) + 15) & ~15u; }

static record header_at(uint32_t at) {
  record r;
  memcpy(&r, prefs_flash() + at, sizeof r);
  return r;
}

static bool erased(uint32_t from, uint32_t to) {
  for (const uint8_t *p = prefs_flash(); from < to; from++)
    if (p[from] != 0xff) return false;
  return true;
}

/* is there a whole record at offset at of the bank that ends at end? */
static bool sound(uint32_t at, uint32_t end, record *r) {
  if (end - at < sizeof *r) return false;
  *r = header_at(at);
  if (r->magic != RECORD || (r->value_len != DELETED && r->value_len > PREFS_VALUE_MAX)) return false;
  if (r->ns_len > PREFS_NAME_MAX || r->key_len > PREFS_NAME_MAX || record_size(r) > end - at) return false;
  uint32_t crc = crc32(0, r, offsetof(record, crc));
  return crc32(crc, prefs_flash() + at + sizeof *r, body_size(r)) == r->crc;
}

static bool names(uint32_t at, const record *r, const char *ns, size_t ns_len, const char *key, size_t key_len) {
  const uint8_t *body = prefs_flash() + at + sizeof *r;
  return r->ns_len == ns_len && r->key_len == key_len && memcmp(body, ns, ns_len) == 0 &&
      memcmp(body + ns_len, key, key_len) == 0;
}

static bool bank_sequence(int bank, uint32_t *sequence) {
  bank_header h;
  memcpy(&h, prefs_flash() + bank * PREFS_BANK, sizeof h);
  *sequence = h.sequence;
  return h.magic == MAGIC && h.crc == crc32(0, &h, offsetof(bank_header, crc));
}

/* the bank in use, or -1 before the first write */
static int current(void) {
  uint32_t a, b;
  bool has_a = bank_sequence(0, &a), has_b = bank_sequence(1, &b);
  if (has_a && has_b) return (int32_t)(b - a) > 0 ? 1 : 0;
  return has_a ? 0 : has_b ? 1 : -1;
}

/* The offset of the last record of a key in a bank from offset from on, 0
   for none, and where the bank's records end */
static uint32_t find(uint32_t from, uint32_t end, const char *ns, const char *key, record *found, uint32_t *tail) {
  uint32_t at = from, last = 0;
  size_t ns_len = strlen(ns), key_len = strlen(key);
  record r;
  for (; sound(at, end, &r); at += record_size(&r)) {
    if (names(at, &r, ns, ns_len, key, key_len)) {
      last = at;
      *found = r;
    }
  }
  if (tail) *tail = at;
  return last;
}

/* Programs n bytes at any offset, page by page; the bytes of a page around
   them are sent as 1s, which change nothing. Then reads them back. */
static int program(uint32_t at, const void *data, uint32_t n) {
  const uint8_t *p = data;
  uint8_t page[PREFS_PAGE];
  for (uint32_t done = 0; done < n;) {
    uint32_t in_page = (at + done) % PREFS_PAGE, k = PREFS_PAGE - in_page;
    if (k > n - done) k = n - done;
    memset(page, 0xff, sizeof page);
    memcpy(page + in_page, p + done, k);
    if (prefs_flash_program(at + done - in_page, page) != 0) return PREFS_FAILED;
    done += k;
  }
  return memcmp(prefs_flash() + at, data, n) == 0 ? PREFS_OK : PREFS_FAILED;
}

/* A record in RAM, one for all: preferences.c lets one call in at a time */
static union {
  record r;
  uint8_t bytes[(sizeof(record) + 2 * PREFS_NAME_MAX + PREFS_VALUE_MAX + 15) & ~15u];
} made;

static uint32_t make(const char *ns, const char *key, const char *value) {
  memset(&made, 0xff, sizeof made);
  made.r.magic = RECORD;
  made.r.ns_len = (uint8_t)strlen(ns);
  made.r.key_len = (uint8_t)strlen(key);
  made.r.value_len = value ? (uint16_t)strlen(value) : DELETED;
  uint8_t *body = made.bytes + sizeof made.r;
  memcpy(body, ns, made.r.ns_len);
  memcpy(body + made.r.ns_len, key, made.r.key_len);
  if (value) memcpy(body + made.r.ns_len + made.r.key_len, value, made.r.value_len);
  made.r.crc = crc32(crc32(0, &made.r, offsetof(record, crc)), body, body_size(&made.r));
  return record_size(&made.r);
}

/* Is the record at offset at (r) a value, and the last of its key before
   tail? The records up to there have been found sound: their CRCs are not
   worked out again for each of the others. */
static bool in_force(uint32_t at, uint32_t tail, const record *r) {
  if (r->value_len == DELETED) return false;
  const char *ns = (const char *)prefs_flash() + at + sizeof *r;
  for (uint32_t later = at + record_size(r); later < tail;) {
    record l = header_at(later);
    if (names(later, &l, ns, r->ns_len, ns + r->ns_len, r->key_len)) return false;
    later += record_size(&l);
  }
  return true;
}

/* Copies what is in force in bank from (-1: nothing yet), less the key of
   made, to the other bank, then made unless it is a deletion, then the
   header that puts that bank in use. */
static int move(int from, const char *ns, const char *key) {
  int to = from == 0 ? 1 : 0;
  uint32_t base = (uint32_t)to * PREFS_BANK, out = base + FIRST, sequence = 0;
  if (prefs_flash_erase(base, PREFS_BANK) != 0) return PREFS_FAILED;
  if (from >= 0) {
    uint32_t first = (uint32_t)from * PREFS_BANK + FIRST, tail;
    record r;
    bank_sequence(from, &sequence);
    find(first, first - FIRST + PREFS_BANK, ns, key, &r, &tail);
    for (uint32_t at = first; at < tail; at += record_size(&r)) {
      r = header_at(at);
      if (names(at, &r, ns, strlen(ns), key, strlen(key)) || !in_force(at, tail, &r)) continue;
      uint8_t copy[64]; /* the flash cannot be read while it is written */
      for (uint32_t done = 0; done < record_size(&r); done += sizeof copy) {
        uint32_t n = record_size(&r) - done;
        if (n > sizeof copy) n = sizeof copy;
        memcpy(copy, prefs_flash() + at + done, n);
        if (program(out + done, copy, n) != 0) return PREFS_FAILED;
      }
      out += record_size(&r);
    }
  }
  if (made.r.value_len != DELETED) {
    uint32_t size = record_size(&made.r);
    if (size > base + PREFS_BANK - out) return PREFS_FULL;
    if (program(out, made.bytes, size) != 0) return PREFS_FAILED;
  }
  bank_header h = { .magic = MAGIC, .sequence = sequence + 1 };
  h.crc = crc32(0, &h, offsetof(bank_header, crc));
  return program(base, &h, sizeof h);
}

int prefs_get(const char *ns, const char *key, char *value) {
  int bank = current();
  record r;
  value[0] = '\0';
  if (bank < 0) return PREFS_NOT_FOUND;
  uint32_t base = (uint32_t)bank * PREFS_BANK;
  uint32_t at = find(base + FIRST, base + PREFS_BANK, ns, key, &r, NULL);
  if (!at || r.value_len == DELETED) return PREFS_NOT_FOUND;
  memcpy(value, prefs_flash() + at + sizeof r + r.ns_len + r.key_len, r.value_len);
  value[r.value_len] = '\0';
  return PREFS_OK;
}

int prefs_set(const char *ns, const char *key, const char *value) {
  int bank = current();
  uint32_t size = make(ns, key, value);
  if (bank < 0) return value ? move(-1, ns, key) : PREFS_OK;
  uint32_t base = (uint32_t)bank * PREFS_BANK, end = base + PREFS_BANK, tail;
  record r;
  uint32_t at = find(base + FIRST, end, ns, key, &r, &tail);
  /* nothing to change: nothing to wear */
  if (!value && (!at || r.value_len == DELETED)) return PREFS_OK;
  if (value && at && memcmp(&r, &made.r, sizeof r) == 0 &&
      memcmp(prefs_flash() + at + sizeof r, made.bytes + sizeof r, body_size(&r)) == 0)
    return PREFS_OK;
  if (size <= end - tail && erased(tail, tail + size) && program(tail, made.bytes, size) == 0) return PREFS_OK;
  return move(bank, ns, key);
}
