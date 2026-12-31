# Stops the build when a page lacks one of the site's languages, or when its
# files disagree on the pins drawn.
class Builders::Translations < SiteBuilder
  def build
    hook :site, :pre_render do |site|
      pages = site.collections.pages.resources.select { |page| %w[doc home].include?(page.data.layout) }
      pages.group_by { |page| page.relative_path.to_s.sub(/(\.[a-z]{2})?\.md\z/, "") }.each do |path, group|
        missing = site.config.available_locales - group.map { |page| page.data.locale.to_sym }
        raise "#{path}.md has no translation: #{missing.join(", ")}" unless missing.empty?
        raise "#{path}.md and its translations draw different pins" if group.map { |page| page.data.pins }.uniq.size > 1
      end
    end
  end
end
