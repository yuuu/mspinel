# Mbed TLS, with PicoRuby's interface (picoruby-mbedtls): MbedTLS::Digest,
# HMAC, CMAC, Cipher and PKey::RSA / PKey::EC, on the chip's own SHA and AES
# where it has them. The C half is mbedtls.c and each port's
# (include/mspinel_mbedtls.h, ports/).
#
# The streaming objects keep their C context, and the buffer the C writes
# their results to, in IO::Buffers, so the GC frees them with the object; a
# key is kept as its PEM. `free` is there for PicoRuby's sake and does
# nothing, as in PicoRuby.
module MspinelMbedtls
  ffi_const :MSPINEL_SHA1, 1
  ffi_const :MSPINEL_SHA256, 2
  ffi_const :MSPINEL_CBC, 1
  ffi_const :MSPINEL_GCM, 2
  ffi_const :MSPINEL_PK_RSA, 1
  ffi_const :MSPINEL_PK_EC, 2
  ffi_const :MSPINEL_PEM_MAX, 8192

  ffi_func :mspinel_digest_size, [], :int
  ffi_func :mspinel_digest_start, [:ptr, :int], :int
  ffi_func :mspinel_digest_update, [:ptr, :str, :size_t], :int
  ffi_func :mspinel_digest_finish, [:ptr, :ptr, :size_t], :int

  ffi_func :mspinel_hmac_size, [], :int
  ffi_func :mspinel_hmac_start, [:ptr, :str, :size_t], :int
  ffi_func :mspinel_hmac_reset, [:ptr], :int
  ffi_func :mspinel_hmac_update, [:ptr, :str, :size_t], :int
  ffi_func :mspinel_hmac_finish, [:ptr, :ptr, :size_t], :int

  ffi_func :mspinel_cmac_size, [], :int
  ffi_func :mspinel_cmac_start, [:ptr, :str, :size_t], :int
  ffi_func :mspinel_cmac_reset, [:ptr], :int
  ffi_func :mspinel_cmac_update, [:ptr, :str, :size_t], :int
  ffi_func :mspinel_cmac_finish, [:ptr, :ptr, :size_t], :int

  ffi_func :mspinel_cipher_size, [], :int
  ffi_func :mspinel_cipher_start, [:ptr, :int, :int], :int
  ffi_func :mspinel_cipher_set_op, [:ptr, :int], :int
  ffi_func :mspinel_cipher_set_key, [:ptr, :str, :size_t], :int
  ffi_func :mspinel_cipher_set_iv, [:ptr, :str, :size_t], :int
  ffi_func :mspinel_cipher_update_ad, [:ptr, :str, :size_t], :int
  ffi_func :mspinel_cipher_update, [:ptr, :str, :size_t, :ptr, :size_t], :int
  ffi_func :mspinel_cipher_finish, [:ptr, :ptr, :size_t], :int
  ffi_func :mspinel_cipher_tag, [:ptr, :ptr, :size_t], :int
  ffi_func :mspinel_cipher_check_tag, [:ptr, :str, :size_t], :int

  ffi_func :mspinel_pk_signature_max, [], :int
  ffi_func :mspinel_pk_parse, [:str, :size_t, :int, :ptr, :size_t], :int
  ffi_func :mspinel_pk_public, [:str, :size_t, :ptr, :size_t], :int
  ffi_func :mspinel_pk_generate_rsa, [:int, :int, :ptr, :size_t], :int
  ffi_func :mspinel_pk_generate_ec, [:str, :ptr, :size_t], :int
  ffi_func :mspinel_pk_sign, [:str, :size_t, :int, :str, :size_t, :ptr, :size_t], :int
  ffi_func :mspinel_pk_verify, [:str, :size_t, :int, :str, :size_t, :str, :size_t], :int
  ffi_func :mspinel_reason, [], :str

  # rc when it is not an error; raises klass otherwise
  def self.check(rc, what, klass = RuntimeError)
    raise klass, "#{what}: #{MspinelMbedtls.mspinel_reason}" if rc < 0
    rc
  end

  # the rc bytes a call wrote to buf, once check has passed it
  def self.out(buf, rc, what, klass = RuntimeError)
    MspinelMbedtls.check(rc, what, klass)
    buf.get_string(0, rc)
  end
end

module MbedTLS
  class Digest
    SUPPORTED_ALGORITHMS = {
      sha1: MspinelMbedtls::MSPINEL_SHA1,
      sha256: MspinelMbedtls::MSPINEL_SHA256
    }

    attr_reader :algorithm #: Integer

    #: (Symbol) -> void
    def initialize(algorithm)
      @algorithm = SUPPORTED_ALGORITHMS[algorithm] || 0
      raise ArgumentError, "invalid algorithm" if @algorithm == 0
      @ctx = IO::Buffer.new(MspinelMbedtls.mspinel_digest_size)
      @out = IO::Buffer.new(32)
      MspinelMbedtls.check(MspinelMbedtls.mspinel_digest_start(@ctx, @algorithm), "Digest")
    end

    #: (String) -> self
    def update(input)
      MspinelMbedtls.check(MspinelMbedtls.mspinel_digest_update(@ctx, input, input.bytesize), "Digest#update")
      self
    end

    #: () -> String
    def finish
      MspinelMbedtls.out(@out, MspinelMbedtls.mspinel_digest_finish(@ctx, @out, @out.size), "Digest#finish")
    end

    #: () -> nil
    def free = nil
  end

  class HMAC
    #: (String, String) -> void
    def initialize(key, digest)
      raise ArgumentError, "Unsupported digest: #{digest}" unless digest.downcase == "sha256"
      @ctx = IO::Buffer.new(MspinelMbedtls.mspinel_hmac_size)
      @out = IO::Buffer.new(32)
      MspinelMbedtls.check(MspinelMbedtls.mspinel_hmac_start(@ctx, key, key.bytesize), "HMAC", ArgumentError)
    end

    #: (String) -> self
    def update(input)
      MspinelMbedtls.check(MspinelMbedtls.mspinel_hmac_update(@ctx, input, input.bytesize), "HMAC#update")
      self
    end

    #: () -> self
    def reset
      MspinelMbedtls.check(MspinelMbedtls.mspinel_hmac_reset(@ctx), "HMAC#reset")
      self
    end

    #: () -> String
    def digest
      MspinelMbedtls.out(@out, MspinelMbedtls.mspinel_hmac_finish(@ctx, @out, @out.size), "HMAC#digest")
    end

    #: () -> String
    def hexdigest
      digest.unpack1("H*")
    end

    #: () -> nil
    def free = nil
  end

  class CMAC
    #: (String, String) -> void
    def initialize(key, digest)
      raise ArgumentError, "Unsupported digest: #{digest}" unless digest.downcase == "aes"
      raise ArgumentError, "Invalid key length: `#{key.inspect}`" unless key.bytesize == 16
      @ctx = IO::Buffer.new(MspinelMbedtls.mspinel_cmac_size)
      @out = IO::Buffer.new(16)
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cmac_start(@ctx, key, key.bytesize), "CMAC", ArgumentError)
    end

    #: (String) -> self
    def update(input)
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cmac_update(@ctx, input, input.bytesize), "CMAC#update")
      self
    end

    #: () -> self
    def reset
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cmac_reset(@ctx), "CMAC#reset")
      self
    end

    #: () -> String
    def digest
      MspinelMbedtls.out(@out, MspinelMbedtls.mspinel_cmac_finish(@ctx, @out, @out.size), "CMAC#digest")
    end

    #: () -> nil
    def free = nil
  end

  class Cipher
    CBC = MspinelMbedtls::MSPINEL_CBC
    GCM = MspinelMbedtls::MSPINEL_GCM
    # name => [mode, key length]
    SUITES = {
      "AES-128-CBC" => [CBC, 16],
      "AES-192-CBC" => [CBC, 24],
      "AES-256-CBC" => [CBC, 32],
      "AES-128-GCM" => [GCM, 16],
      "AES-192-GCM" => [GCM, 24],
      "AES-256-GCM" => [GCM, 32]
    }

    #: () -> Array[String]
    def self.ciphers
      SUITES.keys
    end

    attr_reader :key_len, :iv_len #: Integer

    #: (String) -> void
    def initialize(cipher_suite)
      suite = SUITES[cipher_suite]
      raise ArgumentError, "unsupported cipher suite: #{cipher_suite}" if suite.nil?
      @mode = suite[0]
      @key_len = suite[1]
      @iv_len = @mode == GCM ? 12 : 16
      @ctx = IO::Buffer.new(MspinelMbedtls.mspinel_cipher_size)
      # update writes up to its input's length + 16, and grows this to fit
      @out = IO::Buffer.new(64)
      MspinelMbedtls.mspinel_cipher_start(@ctx, @mode, @key_len)
    end

    #: () -> self
    def encrypt
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cipher_set_op(@ctx, 1), "Cipher#encrypt")
      self
    end

    #: () -> self
    def decrypt
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cipher_set_op(@ctx, 0), "Cipher#decrypt")
      self
    end

    #: (String) -> String
    def key=(key)
      raise ArgumentError, "key length is invalid" if key.bytesize != @key_len
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cipher_set_key(@ctx, key, key.bytesize), "Cipher#key=")
      key
    end

    #: (String) -> String
    def iv=(iv)
      raise ArgumentError, "iv length is invalid" if iv.bytesize != @iv_len
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cipher_set_iv(@ctx, iv, iv.bytesize), "Cipher#iv=")
      iv
    end

    # GCM's associated data, in one piece and before any other
    #: (String) -> self
    def update_ad(input)
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cipher_update_ad(@ctx, input, input.bytesize), "Cipher#update_ad")
      self
    end

    # The whole 16-byte blocks there are so far; the rest comes with a later
    # update, or with finish
    #: (String) -> String
    def update(input)
      need = input.bytesize + 16
      @out.resize(need) if @out.size < need
      rc = MspinelMbedtls.mspinel_cipher_update(@ctx, input, input.bytesize, @out, @out.size)
      MspinelMbedtls.out(@out, rc, "Cipher#update")
    end

    #: () -> String
    def finish
      MspinelMbedtls.out(@out, MspinelMbedtls.mspinel_cipher_finish(@ctx, @out, @out.size), "Cipher#finish")
    end

    #: () -> String
    def write_tag
      MspinelMbedtls.out(@out, MspinelMbedtls.mspinel_cipher_tag(@ctx, @out, @out.size), "Cipher#write_tag")
    end

    #: (String) -> bool
    def check_tag(tag)
      MspinelMbedtls.check(MspinelMbedtls.mspinel_cipher_check_tag(@ctx, tag, tag.bytesize), "Cipher#check_tag") == 1
    end

    #: () -> nil
    def free = nil
  end

  module PKey
    class PKeyError < StandardError
    end

    RSA_TYPE = MspinelMbedtls::MSPINEL_PK_RSA
    EC_TYPE = MspinelMbedtls::MSPINEL_PK_EC
    PEM_MAX = MspinelMbedtls::MSPINEL_PEM_MAX
    SIGNATURE_MAX = MspinelMbedtls.mspinel_pk_signature_max

    # Whether pem, as Mbed TLS writes it, is a private key's: its armor is
    # "-----BEGIN RSA PRIVATE KEY-----", "-----BEGIN EC PRIVATE KEY-----"
    # or "-----BEGIN PUBLIC KEY-----"
    def self.private_pem?(pem)
      pem.include?("PRIVATE KEY-----")
    end

    class PKeyBase
      #: (MbedTLS::Digest, String) -> String
      def sign(digest, input)
        buf = IO::Buffer.new(SIGNATURE_MAX)
        rc = MspinelMbedtls.mspinel_pk_sign(@pem, @pem.bytesize, digest.algorithm, input, input.bytesize,
                                            buf, buf.size)
        MspinelMbedtls.out(buf, rc, "PKey error", PKeyError)
      end

      #: (MbedTLS::Digest, String, String) -> bool
      def verify(digest, signature, input)
        rc = MspinelMbedtls.mspinel_pk_verify(@pem, @pem.bytesize, digest.algorithm,
                                              signature, signature.bytesize, input, input.bytesize)
        MspinelMbedtls.check(rc, "PKey error", PKeyError) == 1
      end

      # the key's PEM as Mbed TLS writes it: the private key when it has one
      #: () -> String
      def to_pem = @pem
      #: () -> String
      def to_s = @pem
      #: () -> String
      def export = @pem
      #: () -> bool
      def public? = true
      #: () -> bool
      def private? = @private_key

      #: () -> nil
      def free = nil

      private

      # reads key (PEM or DER) of type
      #: (String, Integer) -> void
      def load(key, type)
        buf = IO::Buffer.new(PEM_MAX)
        rc = MspinelMbedtls.mspinel_pk_parse(key, key.bytesize, type, buf, buf.size)
        @pem = MspinelMbedtls.out(buf, rc, "PKey error", PKeyError)
        @private_key = PKey.private_pem?(@pem)
      end

      def public_pem
        buf = IO::Buffer.new(PEM_MAX)
        MspinelMbedtls.out(buf, MspinelMbedtls.mspinel_pk_public(@pem, @pem.bytesize, buf, buf.size), "PKey error", PKeyError)
      end
    end

    class RSA < PKeyBase
      # RSA.new(pem) reads a key; RSA.new(bits, exponent = 65537) makes one
      #: (top, ?Integer) -> void
      def initialize(key, exponent = 65537)
        if key.is_a?(Integer)
          buf = IO::Buffer.new(PEM_MAX)
          rc = MspinelMbedtls.mspinel_pk_generate_rsa(key, exponent, buf, buf.size)
          @pem = MspinelMbedtls.out(buf, rc, "PKey error", PKeyError)
          @private_key = true
        else
          load(key, RSA_TYPE)
        end
      end

      #: (Integer, ?Integer) -> RSA
      def self.generate(bits, exponent = 65537)
        new(bits, exponent)
      end

      #: () -> RSA
      def public_key = RSA.new(public_pem)
    end

    class EC < PKeyBase
      #: (String) -> void
      def initialize(key)
        load(key, EC_TYPE)
      end

      #: (?String) -> EC
      def self.generate(curve = "secp256r1")
        buf = IO::Buffer.new(PEM_MAX)
        new(MspinelMbedtls.out(buf, MspinelMbedtls.mspinel_pk_generate_ec(curve, buf, buf.size), "PKey error", PKeyError))
      end

      #: () -> EC
      def public_key = EC.new(public_pem)
    end
  end
end
