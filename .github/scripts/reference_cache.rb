# frozen_string_literal: true

require "digest"
require "json"

# Cache complete document pages only. Jekyll still discovers every page, renders
# the index and redirects, cleans stale paths and writes a fresh site each time.
class ReferenceCache
  def self.open(site, documents)
    dir = ENV["MKREEM_PAGE_CACHE"]
    return unless dir && File.directory?(dir)

    revision = File.read(File.join(site.source, "source-revision.txt")).strip
    return unless revision.match?(/\A[0-9a-f]{40}\z/)

    # Everything shared by the verification-helper document layout. Allow
    # only the generated GitHub source link to vary with the current revision.
    files = Dir.glob("{_config.yml,_layouts/**/*,_includes/**/*,_data/**/*,Gemfile*}",
                     base: site.source).sort.filter_map do |name|
      path = File.join(site.source, name)
      next unless File.file?(path)

      bytes = File.binread(path)
      bytes = bytes.sub("/blob/#{revision}/", "/blob/:revision/") if name == "_includes/document_header.html"
      [name, Digest::SHA256.hexdigest(bytes)]
    end
    context = [files, site.config.values_at("url", "baseurl", "title", "description", "repository"),
               RUBY_VERSION, Gem.loaded_specs.values.map(&:full_name).sort,
               Digest::SHA256.file(__FILE__).hexdigest,
               Digest::SHA256.file(File.join(__dir__, "parallel_pages.rb")).hexdigest]
    new(dir, revision, documents, context)
  end

  def initialize(dir, revision, documents, context)
    @dir = dir
    @revision = revision
    @documents = documents
    @version = digest(context)
    @keys = {}
    @hits = 0
    path = File.join(dir, "pages.json")
    @old = {}
    return unless File.file?(path)

    data = JSON.parse(File.binread(path))
    return unless data.is_a?(Hash) && data["version"] == @version && data["pages"].is_a?(Hash)

    @old = data["pages"]
  rescue JSON::ParserError, Errno::ENOENT
    warn "Jekyll: unreadable reference cache, rebuilding"
  end

  # The helper puts code, bundled code, dependency edges, related titles,
  # timestamps and Verify status in page.data. Never skip arbitrary Liquid.
  def prepare(indices)
    candidates = {}
    indices.each do |i|
      page = @documents[i]
      next if page.content.match?(/\{[{%]/) || !page.data["data"].is_a?(Hash)

      key = digest([page.path, page.url, page.data, page.content])
      @keys[i] = key
      row = @old[key]
      next unless row.is_a?(Array) && row.length == 3 && row.all? { |s| s.is_a?(String) }
      next unless digest([key, row[0], row[1]]) == row[2] && !row[0].empty?

      candidates[i] = row
    end
    @old = nil
    return indices if candidates.empty?

    # Check a fresh page's entire HTML and body before accepting hits.
    probe = candidates.keys.min_by { |i| candidates[i][0].bytesize }
    page = @documents[probe]
    yield page
    if encode(probe) != candidates.delete(probe)
      warn "Jekyll: reference cache probe differs, rebuilding all remaining pages"
      return indices - [probe]
    end
    candidates.each do |i, (html, body, _)|
      @documents[i].output = html.gsub(TOKEN, @revision)
      @documents[i].content = body
    end
    @hits = candidates.size
    indices - [probe] - candidates.keys
  end

  def finish(count)
    rows = {}
    @keys.each do |i, key|
      row = encode(i)
      rows[key] = row if row
    end
    File.write(File.join(@dir, "next.json"), JSON.generate("version" => @version, "pages" => rows))
    File.write(File.join(@dir, "hits"), @hits.to_s)
    warn "Jekyll: reused #{@hits}/#{count} document pages, rendered #{count - @hits}"
  end

  private

  TOKEN = "__MKREEM_CURRENT_REVISION__"

  def digest(data)
    Digest::SHA256.hexdigest(JSON.generate(data))
  end

  def encode(i)
    page = @documents[i]
    html = page.output
    return if !html || html.include?(TOKEN) || page.content.include?(@revision)

    # Never rewrite examples, source code, or author-provided permalinks.
    link = "/blob/#{@revision}/#{page.data['data']['path']}\">View this file on GitHub</a>"
    return unless html.include?(link)

    html = html.sub(link) { link.sub(@revision, TOKEN) }
    html = html.sub("/assets/css/style.css?v=#{@revision}\"", "/assets/css/style.css?v=#{TOKEN}\"")
    return if html.include?(@revision)

    key = @keys.fetch(i)
    [html, page.content, digest([key, html, page.content])]
  end
end
