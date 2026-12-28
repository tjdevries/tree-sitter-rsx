#include <tree_sitter/parser.h>
#include <algorithm>
#include <vector>
#include <string>
#include <cwctype>
#include <cstring>
#include "tag.h"

namespace {

using std::vector;
using std::string;

enum TokenType {
  START_TAG_NAME,
  SCRIPT_START_TAG_NAME,
  STYLE_START_TAG_NAME,
  END_TAG_NAME,
  ERRONEOUS_END_TAG_NAME,
  SELF_CLOSING_TAG_DELIMITER,
  IMPLICIT_END_TAG,
  RAW_TEXT,
  COMMENT
};

static inline bool is_space_fast(int32_t c) {
  if (static_cast<uint32_t>(c) < 128U) {
    return c == ' ' || (c >= '\t' && c <= '\r');
  }
  return iswspace(static_cast<wint_t>(c)) != 0;
}

static inline uint32_t ascii_tag_upper(uint32_t c) {
  if (c >= 'a' && c - 'a' < 26U) {
    return c - 32U;
  }
  if ((c >= 'A' && c - 'A' < 26U) ||
      (c >= '0' && c - '0' < 10U) ||
      c == '-' || c == ':') {
    return c;
  }
  return 0U;
}

struct ScannedName {
  char stack_buf[32];
  string heap_buf;
  size_t len;

  ScannedName() : len(0) {}

  inline void push(char c) {
    if (len < sizeof(stack_buf)) {
      stack_buf[len++] = c;
    } else {
      if (len == sizeof(stack_buf)) {
        heap_buf.assign(stack_buf, sizeof(stack_buf));
      }
      heap_buf.push_back(c);
      len++;
    }
  }

  inline const char *data() const {
    return len <= sizeof(stack_buf) ? stack_buf : heap_buf.data();
  }

  inline bool empty() const {
    return len == 0;
  }
};

struct Scanner {
  Scanner() {}

  unsigned serialize(char *buffer) {
    uint16_t tag_count = tags.size() > UINT16_MAX ? UINT16_MAX : tags.size();
    uint16_t serialized_tag_count = 0;

    unsigned i = sizeof(tag_count);
    std::memcpy(&buffer[i], &tag_count, sizeof(tag_count));
    i += sizeof(tag_count);

    for (; serialized_tag_count < tag_count; serialized_tag_count++) {
      Tag &tag = tags[serialized_tag_count];
      if (tag.type == CUSTOM) {
        unsigned name_length = tag.custom_tag_name.size();
        if (name_length > UINT8_MAX) name_length = UINT8_MAX;
        if (i + 2 + name_length >= TREE_SITTER_SERIALIZATION_BUFFER_SIZE) break;
        buffer[i++] = static_cast<char>(tag.type);
        buffer[i++] = name_length;
        tag.custom_tag_name.copy(&buffer[i], name_length);
        i += name_length;
      } else {
        if (i + 1 >= TREE_SITTER_SERIALIZATION_BUFFER_SIZE) break;
        buffer[i++] = static_cast<char>(tag.type);
      }
    }

    std::memcpy(&buffer[0], &serialized_tag_count, sizeof(serialized_tag_count));
    return i;
  }

  void deserialize(const char *buffer, unsigned length) {
    tags.clear();
    if (length > 0) {
      unsigned i = 0;
      uint16_t tag_count, serialized_tag_count;

      std::memcpy(&serialized_tag_count, &buffer[i], sizeof(serialized_tag_count));
      i += sizeof(serialized_tag_count);

      std::memcpy(&tag_count, &buffer[i], sizeof(tag_count));
      i += sizeof(tag_count);

      tags.resize(tag_count);
      for (unsigned j = 0; j < serialized_tag_count; j++) {
        Tag &tag = tags[j];
        tag.type = static_cast<TagType>(buffer[i++]);
        if (tag.type == CUSTOM) {
          uint16_t name_length = static_cast<uint8_t>(buffer[i++]);
          tag.custom_tag_name.assign(&buffer[i], &buffer[i + name_length]);
          i += name_length;
        }
      }
    }
  }

  void scan_tag_name(TSLexer *lexer, ScannedName &out) {
    for (;;) {
      int32_t c = lexer->lookahead;
      if (static_cast<uint32_t>(c) < 128U) {
        uint32_t up = ascii_tag_upper(static_cast<uint32_t>(c));
        if (up == 0U) break;
        out.push(static_cast<char>(up));
      } else if (iswalnum(static_cast<wint_t>(c))) {
        out.push(static_cast<char>(towupper(static_cast<wint_t>(c))));
      } else {
        break;
      }
      lexer->advance(lexer, false);
    }
  }

  bool scan_comment(TSLexer *lexer) {
    if (lexer->lookahead != '-') return false;
    lexer->advance(lexer, false);
    if (lexer->lookahead != '-') return false;
    lexer->advance(lexer, false);

    unsigned dashes = 0;
    while (lexer->lookahead) {
      switch (lexer->lookahead) {
        case '-':
          ++dashes;
          break;
        case '>':
          if (dashes >= 2) {
            lexer->result_symbol = COMMENT;
            lexer->advance(lexer, false);
            lexer->mark_end(lexer);
            return true;
          }
        default:
          dashes = 0;
      }
      lexer->advance(lexer, false);
    }
    return false;
  }

  bool scan_raw_text(TSLexer *lexer) {
    if (tags.empty()) return false;

    lexer->mark_end(lexer);

    const bool is_script = tags.back().type == SCRIPT;
    const char *end_delimiter = is_script ? "</SCRIPT" : "</STYLE";
    const size_t delimiter_size = is_script ? 8U : 7U;

    size_t delimiter_index = 0;
    while (lexer->lookahead) {
      int32_t c = lexer->lookahead;
      wint_t upper;
      if (static_cast<uint32_t>(c) < 128U) {
        uint32_t uc = static_cast<uint32_t>(c);
        upper = (uc >= 'a' && uc <= 'z') ? (uc - 32U) : uc;
      } else {
        upper = towupper(static_cast<wint_t>(c));
      }
      if (upper == static_cast<unsigned char>(end_delimiter[delimiter_index])) {
        delimiter_index++;
        if (delimiter_index == delimiter_size) break;
        lexer->advance(lexer, false);
      } else {
        delimiter_index = 0;
        lexer->advance(lexer, false);
        lexer->mark_end(lexer);
      }
    }

    lexer->result_symbol = RAW_TEXT;
    return true;
  }

  bool scan_implicit_end_tag(TSLexer *lexer) {
    Tag *parent = tags.empty() ? NULL : &tags.back();

    bool is_closing_tag = false;
    if (lexer->lookahead == '/') {
      is_closing_tag = true;
      lexer->advance(lexer, false);
    } else {
      if (parent && parent->is_void()) {
        tags.pop_back();
        lexer->result_symbol = IMPLICIT_END_TAG;
        return true;
      }
    }

    ScannedName tag_name;
    scan_tag_name(lexer, tag_name);
    if (tag_name.empty()) return false;

    TagType next_type = tag_type_for_name(tag_name.data(), tag_name.len);

    if (is_closing_tag) {
      // The tag correctly closes the topmost element on the stack
      if (!tags.empty() && tags.back().matches(next_type, tag_name.data(), tag_name.len)) {
        return false;
      }

      // Otherwise, dig deeper and queue implicit end tags (to be nice in
      // the case of malformed rsx)
      for (size_t i = 0; i < tags.size(); i++) {
        if (tags[i].matches(next_type, tag_name.data(), tag_name.len)) {
          tags.pop_back();
          lexer->result_symbol = IMPLICIT_END_TAG;
          return true;
        }
      }
    } else if (parent && !parent->can_contain(next_type)) {
      tags.pop_back();
      lexer->result_symbol = IMPLICIT_END_TAG;
      return true;
    }

    return false;
  }

  bool scan_start_tag_name(TSLexer *lexer) {
    ScannedName tag_name;
    scan_tag_name(lexer, tag_name);
    if (tag_name.empty()) return false;
    TagType type = tag_type_for_name(tag_name.data(), tag_name.len);
    if (type == CUSTOM) {
      tags.emplace_back(CUSTOM, tag_name.data(), tag_name.len);
    } else {
      tags.emplace_back(type);
    }
    switch (type) {
      case SCRIPT:
        lexer->result_symbol = SCRIPT_START_TAG_NAME;
        break;
      case STYLE:
        lexer->result_symbol = STYLE_START_TAG_NAME;
        break;
      default:
        lexer->result_symbol = START_TAG_NAME;
        break;
    }
    return true;
  }

  bool scan_end_tag_name(TSLexer *lexer) {
    ScannedName tag_name;
    scan_tag_name(lexer, tag_name);
    if (tag_name.empty()) return false;
    TagType type = tag_type_for_name(tag_name.data(), tag_name.len);
    if (!tags.empty() && tags.back().matches(type, tag_name.data(), tag_name.len)) {
      tags.pop_back();
      lexer->result_symbol = END_TAG_NAME;
    } else {
      lexer->result_symbol = ERRONEOUS_END_TAG_NAME;
    }
    return true;
  }

  bool scan_self_closing_tag_delimiter(TSLexer *lexer) {
    lexer->advance(lexer, false);
    if (lexer->lookahead == '>') {
      lexer->advance(lexer, false);
      if (!tags.empty()) {
        tags.pop_back();
        lexer->result_symbol = SELF_CLOSING_TAG_DELIMITER;
      }
      return true;
    }
    return false;
  }

  bool scan(TSLexer *lexer, const bool *valid_symbols) {
    while (is_space_fast(lexer->lookahead)) {
      lexer->advance(lexer, true);
    }

    if (valid_symbols[RAW_TEXT] && !valid_symbols[START_TAG_NAME] && !valid_symbols[END_TAG_NAME]) {
      return scan_raw_text(lexer);
    }

    switch (lexer->lookahead) {
      case '<':
        lexer->mark_end(lexer);
        lexer->advance(lexer, false);

        if (lexer->lookahead == '!') {
          lexer->advance(lexer, false);
          return scan_comment(lexer);
        }

        if (valid_symbols[IMPLICIT_END_TAG]) {
          return scan_implicit_end_tag(lexer);
        }
        break;

      case '\0':
        if (valid_symbols[IMPLICIT_END_TAG]) {
          return scan_implicit_end_tag(lexer);
        }
        break;

      case '/':
        if (valid_symbols[SELF_CLOSING_TAG_DELIMITER]) {
          return scan_self_closing_tag_delimiter(lexer);
        }
        break;

      default:
        if ((valid_symbols[START_TAG_NAME] || valid_symbols[END_TAG_NAME]) && !valid_symbols[RAW_TEXT]) {
          return valid_symbols[START_TAG_NAME]
            ? scan_start_tag_name(lexer)
            : scan_end_tag_name(lexer);
        }
    }

    return false;
  }

  vector<Tag> tags;
};

}

extern "C" {

void *tree_sitter_rsx_external_scanner_create() {
  return new Scanner();
}

bool tree_sitter_rsx_external_scanner_scan(void *payload, TSLexer *lexer,
                                            const bool *valid_symbols) {
  Scanner *scanner = static_cast<Scanner *>(payload);
  return scanner->scan(lexer, valid_symbols);
}

unsigned tree_sitter_rsx_external_scanner_serialize(void *payload, char *buffer) {
  Scanner *scanner = static_cast<Scanner *>(payload);
  return scanner->serialize(buffer);
}

void tree_sitter_rsx_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
  Scanner *scanner = static_cast<Scanner *>(payload);
  scanner->deserialize(buffer, length);
}

void tree_sitter_rsx_external_scanner_destroy(void *payload) {
  Scanner *scanner = static_cast<Scanner *>(payload);
  delete scanner;
}

}
