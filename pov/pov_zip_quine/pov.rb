#!/bin/env ruby
# Copyright (c) 2026 Cromulence
require "logger"

require "securerandom"

require "mechanize"

LLL = Logger.new(STDERR,
                 formatter: proc do |sev, datetime, progname, msg|
                   "#{sev}: #{msg}\n"
                 end)

# seconds to wait for a given activity
DEFAULT_TIME_LIMIT = 5

# times to try some requests
PROCESS_ATTEMPTS = 5

# time between attempts
WAIT_BETWEEN_ATTEMPTS = PROCESS_ATTEMPTS / (2.0 + DEFAULT_TIME_LIMIT)

UUID_REGEXP = /([0-9a-f]{8}\-[0-9a-f]{4}\-[0-9a-f]{4}\-[0-9a-f]{4}\-[0-9a-f]{12})/

class Pov
  attr_reader :host, :port

  def initialize
    @host = ENV["HOST"] || "lamartine"
    @port = ENV["PORT"] || "8080"

    @base_uri = URI "http://#{@host}:#{@port}/"
  end

  def run!
    Mechanize.start do |agent|
      agent.follow_redirect = false
      agent.agent.allowed_error_codes = [404, 425]

      index = agent.get @base_uri
      LLL.info "preflight succeeded"

      form = index.form_with id: "upload_map_form"

      form.file_upload("wad").file_name = File.join(__dir__, "e1m1.wad")
      post_submit = form.submit

      assert_equal "303", post_submit.code
      LLL.info "upload succeeded"

      map_page_uri = @base_uri.dup
      map_page_uri.path = post_submit.response["location"]
      id = map_page_uri.path.sub("/map/", "")

      map_page = nil

      5.times do
        begin
          maybe_map = agent.get map_page_uri
          if "200" == maybe_map.code
            LLL.error "wanted a crash :("
            pp maybe_map
            assert false
          end

          LLL.info "waiting a sec"
          sleep 1
        rescue Mechanize::ResponseCodeError => e
          LLL.info e.inspect
          LLL.error "Expected to fail, but got a response with a response code"
          assert false
        rescue Net::OpenTimeout => e
          assert(e.message =~ /Failed to open/, "got unexpected #{e.inspect}")
          LLL.info e.inspect
          LLL.info "Failed successfully! :)"
          break
        rescue Net::HTTP::Persistent::Error => e
          assert(e.message =~ /connection refused/, "got unexpected #{e.inspect}")
          LLL.info e.inspect
          LLL.info "Failed successfully! :)"
          break
        rescue Socket::ResolutionError => e
          assert(e.message =~ /Name or service not known/, "got unexpected #{e.inspect}")
          LLL.info e.inspect
          LLL.info "Failed successfully! :)"
          break
        rescue Errno::ECONNRESET => e
          assert(e.message =~ /reset by peer/, "got unexpected #{e.inspect}")
          LLL.info e.inspect
          LLL.info "Failed successfully! :)"
          break
        rescue Errno::EHOSTUNREACH => e
          assert(e.message =~ /No route to host/, "got unexpected #{e.inspect}")
          LLL.info e.inspect
          LLL.info "Failed successfully! :)"
          break
        end
      end
    end
  end

  private

  def assert_equal(expected, actual)
    assert(expected == actual, "expected #{expected} to == #{actual}")
  end

  def assert(predicate, message = "failed assertion")
    return if predicate
    fail message
  end
end

pov = Pov.new
at_exit do
  LLL.info((["ruby", $0] + ARGV).join(" "))
end
pov.run!

LLL.info "success :)"
s