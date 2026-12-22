# frozen_string_literal: true

require_relative "reference_cache"

# Loaded only for the official Pages build step. Jekyll has already generated
# redirects and resolved links when it calls render_pages. Keep site.pages
# complete in each process and leave cleanup and writing the site to Jekyll.
module ParallelPages
  WORKERS = 4

  def self.supported?(site, jekyll, pages)
    jekyll == "3.10.0" && pages.to_s == "232" && Process.respond_to?(:fork) &&
      site.respond_to?(:incremental?) && !site.incremental? &&
      site.respond_to?(:render_pages, true) && site.respond_to?(:render_regenerated, true)
  end

  def self.groups(documents, indices)
    groups = Array.new(WORKERS) { [] }
    loads = Array.new(WORKERS, 0)
    weights = indices.to_h do |i|
      data = documents[i].data["data"] || {}
      size = documents[i].content.to_s.bytesize + data["code"].to_s.bytesize +
             data["bundledCode"].to_s.bytesize
      [i, 1024 + size]
    end
    indices.sort_by { |i| [-weights[i], i] }.each do |i|
      worker = loads.index(loads.min)
      groups[worker] << i
      loads[worker] += weights[i]
    end
    groups
  end

  private

  def render_pages(payload)
    all = pages.flatten
    selected, other = all.each_index.partition { |i| all[i].data["layout"] == "document" }
    if selected.size < WORKERS
      warn "Jekyll: serial rendering (#{selected.size} document pages)"
      return super
    end

    cache = ReferenceCache.open(self, all)
    total = selected.size
    selected = cache.prepare(selected) { |page| render_regenerated(page, payload) } if cache
    groups = ParallelPages.groups(all, selected).reject(&:empty?)
    warn "Jekyll: parallel rendering #{selected.size} document pages in #{groups.map(&:size)}"
    Dir.mktmpdir("jekyll-pages-") do |dir|
      children = []
      begin
        groups.each do |group|
          pid = Process.fork do
            group.each do |i|
              page = all[i]
              render_regenerated(page, payload)
              raise "No output for #{page.path}" if page.output.to_s.empty?
              File.binwrite("#{dir}/#{i}.html", page.output)
              File.binwrite("#{dir}/#{i}.body", page.content)
            end
            Process.exit!(0)
          rescue StandardError => error
            warn error.full_message
            Process.exit!(1)
          end
          children << pid
        end
        other.each { |i| render_regenerated(all[i], payload) }
      ensure
        statuses = children.map { |pid| Process.wait2(pid).last }
      end
      failed = statuses.reject(&:success?)
      raise "Jekyll worker failure: #{failed.join(', ')}" unless failed.empty?

      selected.each do |i|
        all[i].output = File.read("#{dir}/#{i}.html", encoding: "UTF-8")
        all[i].content = File.read("#{dir}/#{i}.body", encoding: "UTF-8")
      end
    end
    cache&.finish(total)
  end
end

# RUBYOPT is inherited by the action's preliminary bundle check as well.
if File.basename($PROGRAM_NAME) == "github-pages" && ARGV.first == "build"
  require "github-pages"
  require "tmpdir"

  Jekyll::Hooks.register(:site, :after_init) do |site|
    warn "Ruby #{RUBY_VERSION}, github-pages #{GitHubPages::VERSION}, Jekyll #{Jekyll::VERSION}"
    if ParallelPages.supported?(site, Jekyll::VERSION, GitHubPages::VERSION)
      site.extend(ParallelPages)
    else
      warn "Jekyll: serial rendering (unsupported version, platform, or incremental mode)"
    end
  end
end
