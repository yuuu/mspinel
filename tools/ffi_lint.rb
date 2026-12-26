# Checks each package's Ruby against the contract its ports implement
# (packages/<name>/include/*.h): every ffi_func and ffi_const must be there,
# with the same types and the same value. Neither compiler sees both sides.
# `rake lint` runs it.
ROOT = File.expand_path("..", __dir__)
# the C types an ffi_func's type may stand for
TYPES = {
  "int" => %w[int], "double" => %w[double], "void" => %w[void], "size_t" => %w[size_t],
  "str" => ["const char *"], "binstr" => ["const char *"], "ptr" => ["void *", "const void *"]
}.freeze

def c_type(param)
  param.strip.sub(/\b(?!int\b|void\b|double\b|size_t\b|char\b|const\b)\w+$/, "").strip.gsub(/\s*\*\s*/, " *")
end

def contract(files)
  text = files.map { |f| File.read(f) }.join("\n").gsub(%r{/\*.*?\*/}m, "")
  funcs = text.scan(/^((?:const )?\w+ \*?)(\w+)\(([^)]*)\)/).to_h do |ret, name, params|
    [name, [c_type(ret), params.strip == "void" ? [] : params.split(",").map { |p| c_type(p) }]]
  end
  [funcs, text.scan(/^#define (\w+)\s+(-?\w+)/).to_h]
end

core = Dir[File.join(ROOT, "core", "include", "*.h")]
errors = []
checked = 0
Dir[File.join(ROOT, "packages", "**", "include")].sort.each do |dir|
  funcs, consts = contract(Dir[File.join(dir, "*.h")] + core)
  Dir[File.join(File.dirname(dir), "*.rb")].sort.each do |rb|
    name = rb.delete_prefix("#{ROOT}/")
    ruby = File.read(rb)
    ruby.scan(/ffi_func :(\w+), \[([^\]]*)\], :(\w+)/) do |func, params, ret|
      checked += 1
      wanted = [ret, *params.scan(/\w+/)]
      have = funcs[func]
      next errors << "#{name}: #{func} is not in the contract" unless have

      have = [have[0], *have[1]]
      ok = have.size == wanted.size && wanted.zip(have).all? { |w, h| TYPES.fetch(w).include?(h) }
      errors << "#{name}: #{func} is (#{have.drop(1).join(", ")}) -> #{have[0]} in the contract" unless ok
    end
    ruby.scan(/ffi_const :(\w+), (-?\w+)/) do |const, value|
      checked += 1
      errors << "#{name}: #{const} is #{consts[const] || "missing"} in the contract, not #{value}" if consts[const] != value
    end
  end
end
abort errors.join("\n") unless errors.empty?
puts "#{checked} bindings match their contracts"
