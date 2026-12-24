# Small values kept in the flash, which outlive a reset and a power cut, as
# Arduino's Preferences keeps them: Strings under keys, in a namespace. They
# are in a log of 16 KB near the end of the flash (prefs_log.c), which a new
# firmware leaves as it is; names of both are at most 15 characters.
#
#   store = Preferences.new("rover")
#   store["route"] = "1200,-300,1571"
#   store["route"]          # => "1200,-300,1571", after any number of resets
#   store.delete("route")
#   store["route"]          # => nil
#
# A value is a String of up to 1023 bytes, without NUL. A write is
# in the flash before it returns, and a power cut in the middle of one leaves
# the old value or the new. It stops both cores for as long as the flash
# takes, 50 ms or so when it erases. An error raises IOError; a name too long,
# ArgumentError. The C half is preferences.c in this package.
module PicoPreferences
  ffi_func :rpspinel_prefs_init, [], :int
  ffi_func :rpspinel_prefs_status, [], :int
  ffi_func :rpspinel_prefs_not_found, [], :int
  ffi_func :rpspinel_prefs_get_str, [:str, :str], :str
  ffi_func :rpspinel_prefs_set_str, [:str, :str, :str], :int
  ffi_func :rpspinel_prefs_erase, [:str, :str], :int
  ffi_func :rpspinel_err_name, [:int], :str
end

class Preferences
  NAME_MAX = 15

  attr_reader :namespace #: String

  #: (top) -> void
  def initialize(namespace)
    @namespace = Preferences.check_name(namespace.to_s, "namespace")
    err = PicoPreferences.rpspinel_prefs_init
    raise IOError, "Preferences: init failed (#{PicoPreferences.rpspinel_err_name(err)})" if err != 0
  end

  # The value of key, or nil when there is none
  #: (top) -> String?
  def [](key)
    k = Preferences.check_name(key.to_s, "key")
    value = PicoPreferences.rpspinel_prefs_get_str(@namespace, k)
    err = PicoPreferences.rpspinel_prefs_status
    return nil if err == PicoPreferences.rpspinel_prefs_not_found
    raise IOError, "Preferences: reading #{k} failed (#{PicoPreferences.rpspinel_err_name(err)})" if err != 0
    value
  end

  #: (top, top) -> void
  def []=(key, value)
    k = Preferences.check_name(key.to_s, "key")
    err = PicoPreferences.rpspinel_prefs_set_str(@namespace, k, value.to_s)
    raise IOError, "Preferences: writing #{k} failed (#{PicoPreferences.rpspinel_err_name(err)})" if err != 0
  end

  # Removes key; nothing happens when there is none
  #: (top) -> nil
  def delete(key)
    k = Preferences.check_name(key.to_s, "key")
    err = PicoPreferences.rpspinel_prefs_erase(@namespace, k)
    raise IOError, "Preferences: deleting #{k} failed (#{PicoPreferences.rpspinel_err_name(err)})" if err != 0
    nil
  end

  def self.check_name(name, what)
    raise ArgumentError, "Preferences #{what} too long (#{NAME_MAX} at most): #{name}" if name.empty? || name.size > NAME_MAX
    name
  end
end
