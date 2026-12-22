# frozen_string_literal: true

require "tmpdir"
require_relative "parallel_pages"

# Exercise the worker protocol with real child processes and no external gems.
Page = Struct.new(:path, :data, :content, :output)

class Site
  attr_reader :pages
  attr_accessor :incremental

  def initialize(count)
    @pages = Array.new(count) do |i|
      data = { "code" => "cpp", "bundledCode" => "x" * (i < 4 ? 100_000 : 1) }
      Page.new("#{i}.md", { "layout" => "document", "data" => data }, "本文 #{i}")
    end
    pages << Page.new("index.md", { "layout" => "toppage" }, "一覧")
  end

  def incremental?
    !!incremental
  end

  def render(fail_at = nil)
    render_pages(fail_at)
  end

  private

  def render_pages(payload)
    pages.each { |page| render_regenerated(page, payload) }
  end

  def render_regenerated(page, fail_at)
    raise "duplicate rendering" if page.output
    Process.exit!(7) if page.path == fail_at && Process.pid != PARENT
    page.content = "<p>#{page.content}</p>"
    page.output = "#{Process.pid}:#{pages.size}:#{page.path}:#{page.content}"
  end
end

PARENT = Process.pid
site = Site.new(19)
raise unless ParallelPages.supported?(site, "3.10.0", 232)
raise if ParallelPages.supported?(site, "4.0.0", 232)
raise if ParallelPages.supported?(site, "3.10.0", 999)
site.incremental = true
raise if ParallelPages.supported?(site, "3.10.0", 232)
site.incremental = false

site.extend(ParallelPages).render
workers = site.pages.take(19).map { |page| page.output.split(":").first.to_i }
raise unless workers.first(4).uniq.size == 4 && !workers.include?(PARENT)
site.pages.each_with_index do |page, i|
  raise unless page.output == "#{workers[i] || PARENT}:20:#{page.path}:#{page.content}"
  raise unless page.content == "<p>#{i == 19 ? '一覧' : "本文 #{i}"}</p>"
end

small = Site.new(2)
small.extend(ParallelPages).render
raise unless small.pages.all? { |page| page.output.start_with?("#{PARENT}:") }

broken = Site.new(8)
begin
  broken.extend(ParallelPages).render("2.md")
  raise "worker failed without stopping the build"
rescue RuntimeError => error
  raise unless error.message.include?("Jekyll worker failure")
end
raise unless broken.pages.take(8).all? { |page| page.output.nil? }
puts "Jekyll partitioning, complete page context, serial fallback and failure propagation passed."
