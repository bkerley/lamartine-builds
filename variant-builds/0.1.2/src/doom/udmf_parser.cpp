#include "udmf_parser.hpp"

#include <charconv>
#include <iostream>
#include <stack>
#include <stdexcept>
#include <tao/pegtl.hpp>
#include <unordered_map>
#include <utility>
#include <variant>

using namespace doom;

namespace parser {
using namespace tao::pegtl;

// Optional whitespace (including newlines)
struct ows : star<one<' ', '\t', '\r', '\n', '\f'>> {};

// Identifier: [A-Za-z_]+[A-Za-z0-9_]*
struct identifier : seq<plus<ranges<'A', 'Z', 'a', 'z', '_'>>,
                        star<ranges<'A', 'Z', 'a', 'z', '0', '9', '_'>>> {};

// Integer patterns
struct decimal_integer : seq<opt<one<'+', '-'>>, range<'1', '9'>, star<digit>> {
};
struct octal_integer : seq<one<'0'>, plus<range<'0', '7'>>> {};
struct hex_integer : seq<string<'0', 'x'>, plus<xdigit>> {};
struct zero : one<'0'> {};

struct integer : sor<hex_integer, octal_integer, decimal_integer, zero> {};

// Float: [+-]?[0-9]+ "." [0-9]* ([eE][+-]?[0-9]+)?
struct exponent : seq<one<'e', 'E'>, opt<one<'+', '-'>>, plus<digit>> {};
struct float_number : seq<opt<one<'+', '-'>>, plus<digit>, one<'.'>,
                          star<digit>, opt<exponent>> {};

// Quoted string: "..."
struct escaped_char : seq<one<'\\'>, any> {};
struct not_escaped_char : not_one<'\\', '"'> {};
struct string_content : star<sor<escaped_char, not_escaped_char>> {};
struct quoted_string : seq<one<'"'>, string_content, one<'"'>> {};

// Keyword: anything that's not special characters
struct keyword
    : plus<not_one<'{', '}', '(', ')', ';', '"', '\'', '\n', '\t', ' '>> {};

// Value can be float, integer, quoted string, or keyword (order matters for
// parsing)
struct value : sor<float_number, integer, quoted_string, keyword> {};

// Assignment: Identifier = Value ;
struct assignment_expr
    : seq<identifier, ows, one<'='>, ows, value, one<';'>, ows> {};

// Expression list: one or more assignments
struct expr_list : plus<assignment_expr> {};

// Block: Identifier { ExprList }
struct block : seq<identifier, ows, one<'{'>, ows, expr_list, one<'}'>, ows> {};

// Global expression: block or assignment
struct global_expr : sor<block, assignment_expr> {};

// Global expression list: one or more global expressions
struct global_expr_list : plus<global_expr> {};

// Translation unit: the top-level rule
struct translation_unit : seq<ows, global_expr_list, ows, eof> {};

// Grammar entry point
struct grammar : must<translation_unit> {};
} // namespace parser

namespace actions {
using namespace parser;

class Identifier : public std::string {
public:
  Identifier() = default;
  Identifier(const std::string& s) : std::string(s) {}
};
class QuotedString : public std::string {
public:
  QuotedString() = default;
  QuotedString(const std::string& s) : std::string(s) {}
};

struct AssignmentValue
    : std::variant<Identifier, double, int32_t, QuotedString> {
  Identifier identifier() const {
    if (this->index() != 0) {
      throw std::runtime_error("Expected an identifier, got " + inspect());
    }
    return std::get<Identifier>(*this);
  }

  double number() const {
    if (this->index() == 2) {
      // we're an integer
      return (double)std::get<int32_t>(*this);
    }
    if (this->index() != 1) {
      throw std::runtime_error("Expected a number, got " + inspect());
    }
    return std::get<double>(*this);
  }

  int32_t integer() const {
    if (this->index() != 2) {
      throw std::runtime_error("Expected an integer, got " + inspect());
    }
    return std::get<int32_t>(*this);
  }

  QuotedString quoted_string() const {
    if (this->index() != 3) {
      throw std::runtime_error("Expected a quoted string, got " + inspect());
    }
    return std::get<QuotedString>(*this);
  }

  bool boolean() const {
    if (this->index() == 0) {
      return "true" == static_cast<std::string>(std::get<Identifier>(*this));
    }

    return false;
  }

  std::string inspect() const {
    switch (this->index()) {
      case 0:
        return "Identifier: " +
               static_cast<std::string>(std::get<Identifier>(*this));
      case 1:
        return "Number: " + std::to_string(std::get<double>(*this));
      case 2:
        return "Integer: " + std::to_string(std::get<int32_t>(*this));
      case 3:
        return "QuotedString: " +
               static_cast<std::string>(std::get<QuotedString>(*this));
      default:
        return "Unknown";
    }
  }
};

using AssignmentsCollection = std::unordered_map<std::string, AssignmentValue>;

struct RunningState {
  std::string quoted_string;
  std::stack<AssignmentValue> valuables;
  AssignmentsCollection assignments;
};

using State = std::pair<RunningState, doom::Map>;

namespace mk {
AssignmentValue get(const AssignmentsCollection col,
                    const std::string& identifier) {
  auto found = col.find(identifier);
  if (found == col.end()) {
    throw std::runtime_error("Identifier '" + identifier +
                             "' not found in assignments");
  }
  return found->second;
}
Vertex vertex(const AssignmentsCollection& exprs) {
  Vertex vertex;
  vertex.x = mk::get(exprs, "x").number();
  vertex.y = mk::get(exprs, "y").number();
  return vertex;
}

Linedef linedef(const AssignmentsCollection& exprs) {
  Linedef linedef;
  linedef.v1i = mk::get(exprs, "v1").integer();
  linedef.v2i = mk::get(exprs, "v2").integer();
  linedef.fsi = mk::get(exprs, "sidefront").integer();
  if (exprs.count("sideback")) {
    linedef.bsi = mk::get(exprs, "sideback").integer();
  }
  if (exprs.count("secret")) {
    linedef.secret = mk::get(exprs, "secret").boolean();
  }
  return linedef;
}

Sidedef sidedef(const AssignmentsCollection& exprs) {
  Sidedef sidedef;
  sidedef.si = mk::get(exprs, "sector").integer();
  return sidedef;
}

Sector sector(const AssignmentsCollection& exprs) {
  Sector sector;
  sector.texturefloor = mk::get(exprs, "texturefloor").quoted_string();
  if (exprs.count("textureceiling")) {
    sector.textureceiling = mk::get(exprs, "textureceiling").quoted_string();
  } else {
    sector.textureceiling = "F_SKY1"; // Default ceiling texture
  }
  sector.heightceiling = mk::get(exprs, "heightceiling").integer();
  sector.heightfloor = mk::get(exprs, "heightfloor").integer();
  return sector;
}
} // namespace mk

template <typename Rule> struct udmf_action : tao::pegtl::nothing<Rule> {};

template <> struct udmf_action<parser::identifier> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    st.first.valuables.push({Identifier(in.string())});
  }
};

template <> struct udmf_action<decimal_integer> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    int32_t got;
    std::from_chars(in.begin(), in.end(), got);
    st.first.valuables.push({got});
  }
};
template <> struct udmf_action<hex_integer> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    int32_t got;
    std::from_chars(in.begin() + 2, in.end(), got, 16);
    st.first.valuables.push({got});
  }
};
template <> struct udmf_action<octal_integer> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    int32_t got;
    std::from_chars(in.begin(), in.end(), got, 8);
    st.first.valuables.push({got});
  }
};
template <> struct udmf_action<zero> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    st.first.valuables.push({0});
  }
};

template <> struct udmf_action<float_number> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    double got;
    std::from_chars(in.begin(), in.end(), got);
    st.first.valuables.push({got});
  }
};

template <> struct udmf_action<escaped_char> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    st.first.quoted_string.push_back(in.begin()[1]);
  }
};
template <> struct udmf_action<not_escaped_char> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    st.first.quoted_string.push_back(in.begin()[0]);
  }
};
template <> struct udmf_action<quoted_string> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    st.first.valuables.push({QuotedString(st.first.quoted_string)});
    st.first.quoted_string.clear();
  }
};

template <> struct udmf_action<parser::keyword> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    st.first.valuables.push({Identifier(in.string())});
  }
};

template <> struct udmf_action<assignment_expr> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    auto& state = st.first;
    auto value = state.valuables.top();
    state.valuables.pop();
    auto identifier = state.valuables.top().identifier();
    state.valuables.pop();
    state.assignments[static_cast<std::string>(identifier)] = value;
  }
};
template <> struct udmf_action<block> {
  template <typename ActionInput>
  static void apply(const ActionInput& in, State& st) {
    auto& state = st.first;
    auto& map = st.second;
    auto block_name =
        static_cast<std::string>(state.valuables.top().identifier());
    state.valuables.pop();
    auto& exprs = state.assignments;

    if (block_name == "vertex") {
      map.vertices.push_back(mk::vertex(exprs));
    } else if (block_name == "linedef") {
      map.linedefs.push_back(mk::linedef(exprs));
    } else if (block_name == "sidedef") {
      map.sidedefs.push_back(mk::sidedef(exprs));
    } else if (block_name == "sector") {
      map.sectors.push_back(mk::sector(exprs));
    }

    state.assignments.clear();
  }
};
} // namespace actions

UdmfParser::UdmfParser(const std::string& textmap) {
  try {
    tao::pegtl::memory_input<> input(textmap, "textmap");

    actions::State state;

    tao::pegtl::parse<parser::grammar, actions::udmf_action>(input, state);

    map = std::move(state.second);
    map.index_vertexes();
    map.index_sectors();
    map.index_linedefs();
    map.index_sidedefs();

    for (auto& linedef : map.linedefs) {
      linedef.materialize(map);
    }

  } catch (const tao::pegtl::parse_error& e) {
    auto positions = e.positions();
    std::string position_description;
    if (!positions.empty()) {
      position_description = std::to_string(positions[0].line) + ":" +
                             std::to_string(positions[0].column);
    } else {
      position_description = "unknown position";
    }

    if (1 < positions.size()) {
      std::cerr << "Multiple parse errors at: ";
      for (const auto& pos : positions) {
        std::cerr << "  " << pos.line << ":" << pos.column << std::endl;
      }
    }

    throw std::runtime_error("UDMF parsing failed @ " + position_description +
                             " " + std::string(e.what()));
  } catch (const std::exception& e) {
    throw std::runtime_error("UDMF parsing failed: " + std::string(e.what()));
  }
}
