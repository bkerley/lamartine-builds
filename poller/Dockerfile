# Copyright 2026 Cromulence

FROM ruby:3.4
RUN mkdir /poller
COPY . /poller
WORKDIR /poller
RUN bundle
RUN mkdir /poller/tmp
CMD ["ruby", "./poller.rb"]
