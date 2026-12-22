# frozen_string_literal: true

require "tmpdir"
require_relative "reference_cache"

Doc = Struct.new(:path, :url, :data, :content, :output)

def fixture
  Array.new(9) do |i|
    path = "#{i}.hpp"
    data = { "path" => path, "code" => "source", "bundledCode" => "header + source",
             "_extendedRequiredBy" => [], "verificationStatus" => "AC" }
    Doc.new("#{path}.md", "/#{path}.html", { "data" => data }, "使い方")
  end
end

def render(doc, revision, theme = "")
  doc.content = "<p>#{doc.content}</p>"
  path = doc.data["data"]["path"]
  doc.output = "#{theme}<a href=\"https://github.com/o/r/blob/#{revision}/#{path}\">View this file on GitHub</a>" \
               "<link href=\"/assets/css/style.css?v=#{revision}\">#{doc.content} #{doc.data}"
end

Dir.mktmpdir do |dir|
  a = "a" * 40
  b = "b" * 40
  docs = fixture
  cache = ReferenceCache.new(dir, a, docs, ["theme"])
  raise unless cache.prepare((0...9).to_a).length == 9
  docs.each { |doc| render(doc, a) }
  cache.finish(9)
  input = File.join(dir, "pages.json")
  File.rename(File.join(dir, "next.json"), input)

  docs = fixture
  docs[1].content = "修正"
  docs[2].data["data"]["bundledCode"] = "changed include"
  docs[3].data["data"]["verificationStatus"] = "WA"
  docs[4].data["data"]["_extendedRequiredBy"] << "new.hpp"
  docs[5].content = "{{ site.time }}"
  docs[6].url = "/moved"
  fresh = fixture
  cache = ReferenceCache.new(dir, b, docs, ["theme"])
  misses = cache.prepare((0...9).to_a) { |page| render(page, b) }
  raise unless misses == (1..6).to_a
  [0, 7, 8].each do |i|
    render(fresh[i], b)
    raise unless docs[i] == fresh[i]
  end
  raise unless docs[1..6].all? { |page| page.output.nil? }
  raise unless ReferenceCache.new(dir, b, fixture, ["new theme"]).prepare([0, 1]) == [0, 1]

  docs = fixture
  cache = ReferenceCache.new(dir, b, docs, ["theme"])
  raise unless cache.prepare([0, 1, 2]) { |page| render(page, b, "unexpected") }.size == 2
  raise unless docs.count { |page| page.output } == 1

  data = JSON.parse(File.read(input))
  data["pages"].values.each { |row| row[0] = "broken" }
  File.write(input, JSON.generate(data))
  raise unless ReferenceCache.new(dir, b, fixture, ["theme"]).prepare([0, 1]) == [0, 1]
  File.write(input, "[")
  raise unless ReferenceCache.new(dir, b, fixture, ["theme"]).prepare([0, 1]) == [0, 1]
end
puts "Document cache invalidation, fresh links, probe and corrupt-cache fallback passed."