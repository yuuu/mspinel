# The site's configuration. Site-wide text (the title, the repository's
# URL) is in src/_data/site_metadata.yml, the interface's words in
# src/_locales/, the sidebar in src/_data/sidebar.yml.
Bridgetown.configure do |_config|
  # Where the site is served (Cloudflare Pages). A custom domain changes
  # this alone: every link in the site is relative to the root.
  url "https://mspinel.pages.dev"

  template_engine "erb"

  # guides/tasks.md is served as /guides/tasks/, and its translation,
  # guides/tasks.ja.md, as /ja/guides/tasks/.
  permalink "pretty"
  available_locales [:en, :ja]
  default_locale :en
  prefix_default_locale false
end
