require 'nokogiri'

class SvgDiff
  def initialize(expected, actual)
    @expected = Nokogiri::XML(expected)
    @actual = Nokogiri::XML(actual)
  end

  def inspect
    {
      match_root: @match_root,
      match_patterns: @match_patterns,
      match_bg: @match_bg,
      match_sectors: @match_sectors,
      first_mismatch: @first_mismatch
    }.inspect
  end

  def they_match?
    return true if @expected.to_s == @actual.to_s

    return false unless match_root?
    return false unless match_patterns?
    return false unless match_bg?
    return false unless match_sectors?

    true
  end

  private

  def match_root?
    return @match_root if defined?(@match_root)

    expected_root = @expected.root
    actual_root = @actual.root

    return @match_root = attrs_match?(expected_root, actual_root)
  end

  def match_patterns?
    return @match_patterns if defined?(@match_patterns)

    @match_patterns = @expected.css('pattern').all? do |expected_pattern|
      @first_mismatch = expected_pattern
      actual_pattern = @actual.at_css("pattern##{expected_pattern['id']}")
      next false unless actual_pattern

      next false unless attrs_match?(expected_pattern, actual_pattern)

      expected_image = expected_pattern.at_css('image')
      actual_image = actual_pattern.at_css('image')

      next false unless expected_image && actual_image

      next false unless attrs_match?(expected_image, actual_image)

      @first_mismatch = nil
      true
    end
  end

  def match_bg?
    return @match_bg if defined?(@match_bg)

    expected_bg = @expected.at_css('rect')
    actual_bg = @actual.at_css('rect')

    return @match_bg = false unless expected_bg && actual_bg
    return @match_bg = false unless attrs_match?(expected_bg, actual_bg)

    @match_bg = true
  end

  def match_sectors?
    return @match_sectors if defined?(@match_sectors)
    #  <path d="M -300.000000,-3228.000000 L -252.000000,-3244.000000 L -204.000000,-3240.000000 L -196.000000,-3212.000000 L -312.000000,-3164.000000 L -320.000000,-3204.000000 Z" fill="url(#BLOOD1)" fill-rule="evenodd"></path>
    expected_paths = @expected.css('path[fill-rule="evenodd"]')
    actual_paths = @actual.css('path[fill-rule="evenodd"]')

    return false unless expected_paths.size == actual_paths.size

    @match_sectors = expected_paths.all? do |expected_path|
      # i hate this lmao
      expected_point_sequence = expected_path['d'].
        split(/[a-zA-Z]/).
        map(&:strip).
        sort

      actual_with_same_fill = @actual.css("path[fill='#{expected_path['fill']}'][fill-rule='evenodd']")
      next false if actual_with_same_fill.empty?
      
      actual_with_same_fill.any? do |actual_path|
        actual_point_sequence = actual_path['d'].
          split(/[a-zA-Z]/).
          map(&:strip).
          sort

        next true if expected_point_sequence == actual_point_sequence

        false
      end
    end
  end

  def attrs_match?(expected_el, actual_el)
    expected_el.attribute_nodes.all? do |expected_attr|
      actual_el_attr = actual_el.attribute(expected_attr.name)
      unless actual_el_attr
        @first_mismatch = "<#{expected_el.name}> missing attribute #{expected_attr.name} on #{actual_el.attributes.inspect}"
        return false
      end

      did_match = (actual_el_attr.value == expected_attr.value)

      unless did_match
        @first_mismatch = "<#{expected_el.name}> for #{expected_attr.name}: expected '#{expected_attr.value.inspect}' but got '#{actual_el_attr.inspect}' on #{actual_el.attributes.inspect}"
        return false
      end

      did_match
    end
  end
end