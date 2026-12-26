# Small values kept in the flash, which outlive a reset and a power cut, as
# Arduino's Preferences keeps them: Strings under keys, in a namespace.
# Names of both are at most 15 bytes. On an RP2350 they are in a log of
# 16 KB near the end of the flash, which a new firmware leaves as it is; on
# an ESP32 in ESP-IDF's NVS (non-volatile storage), the "nvs" partition.
#
#   store = Preferences.new("rover")
#   store["route"] = "1200,-300,1571"
#   store["route"]          # => "1200,-300,1571", after any number of resets
#   store.delete("route")
#   store["route"]          # => nil
#
# A value is a String of up to 1023 bytes, without NUL. A write is in the
# flash before it returns, and a power cut in the middle of one leaves the
# old value or the new. On an RP2350 it stops both cores for as long as the
# flash takes, 50 ms or so when it erases. An error raises IOError; a name
# too long, ArgumentError. The C half is preferences.c and each port's
# (include/mspinel_preferences.h, ports/).
module MspinelPreferences
  ffi_const :MSPINEL_PREFS_NAME_MAX, 15
  ffi_const :MSPINEL_PREFS_NOT_FOUND, 1
  ffi_func :mspinel_prefs_init, [], :int
  ffi_func :mspinel_prefs_get, [:str, :str], :int
  ffi_func :mspinel_prefs_value, [], :str
  ffi_func :mspinel_prefs_set, [:str, :str, :str], :int
  ffi_func :mspinel_prefs_delete, [:str, :str], :int
  ffi_func :mspinel_reason, [], :str
end

class Preferences
  NAME_MAX = MspinelPreferences::MSPINEL_PREFS_NAME_MAX

  attr_reader :namespace #: String

  #: (top) -> void
  def initialize(namespace)
    @namespace = Preferences.check_name(namespace.to_s, "namespace")
    check(MspinelPreferences.mspinel_prefs_init, "init")
  end

  # The value of key, or nil when there is none
  #: (top) -> String?
  def [](key)
    k = Preferences.check_name(key.to_s, "key")
    err = MspinelPreferences.mspinel_prefs_get(@namespace, k)
    return nil if err == MspinelPreferences::MSPINEL_PREFS_NOT_FOUND
    check(err, "reading #{k}")
    MspinelPreferences.mspinel_prefs_value
  end

  #: (top, top) -> void
  def []=(key, value)
    k = Preferences.check_name(key.to_s, "key")
    check(MspinelPreferences.mspinel_prefs_set(@namespace, k, value.to_s), "writing #{k}")
  end

  # Removes key; nothing happens when there is none
  #: (top) -> nil
  def delete(key)
    k = Preferences.check_name(key.to_s, "key")
    check(MspinelPreferences.mspinel_prefs_delete(@namespace, k), "deleting #{k}")
    nil
  end

  def self.check_name(name, what)
    raise ArgumentError, "Preferences #{what} too long (#{NAME_MAX} bytes at most): #{name}" if name.bytesize > NAME_MAX
    raise ArgumentError, "Preferences #{what} is empty" if name.empty?
    name
  end

  private

  def check(err, what)
    raise IOError, "Preferences: #{what} failed: #{MspinelPreferences.mspinel_reason}" if err != 0
  end
end
