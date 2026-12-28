#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

using std::string;

enum TagType {
  AREA,
  BASE,
  BASEFONT,
  BGSOUND,
  BR,
  COL,
  COMMAND,
  EMBED,
  FRAME,
  HR,
  IMAGE,
  IMG,
  INPUT,
  ISINDEX,
  KEYGEN,
  LINK,
  MENUITEM,
  META,
  NEXTID,
  PARAM,
  SOURCE,
  TRACK,
  WBR,
  END_OF_VOID_TAGS,

  A,
  ABBR,
  ADDRESS,
  ARTICLE,
  ASIDE,
  AUDIO,
  B,
  BDI,
  BDO,
  BLOCKQUOTE,
  BODY,
  BUTTON,
  CANVAS,
  CAPTION,
  CITE,
  CODE,
  COLGROUP,
  DATA,
  DATALIST,
  DD,
  DEL,
  DETAILS,
  DFN,
  DIALOG,
  DIV,
  DL,
  DT,
  EM,
  FIELDSET,
  FIGCAPTION,
  FIGURE,
  FOOTER,
  FORM,
  H1,
  H2,
  H3,
  H4,
  H5,
  H6,
  HEAD,
  HEADER,
  HGROUP,
  HTML,
  I,
  IFRAME,
  INS,
  KBD,
  LABEL,
  LEGEND,
  LI,
  MAIN,
  MAP,
  MARK,
  MATH,
  MENU,
  METER,
  NAV,
  NOSCRIPT,
  OBJECT,
  OL,
  OPTGROUP,
  OPTION,
  OUTPUT,
  P,
  PICTURE,
  PRE,
  PROGRESS,
  Q,
  RB,
  RP,
  RT,
  RTC,
  RUBY,
  S,
  SAMP,
  SCRIPT,
  SECTION,
  SELECT,
  SLOT,
  SMALL,
  SPAN,
  STRONG,
  STYLE,
  SUB,
  SUMMARY,
  SUP,
  SVG,
  TABLE,
  TBODY,
  TD,
  TEMPLATE,
  TEXTAREA,
  TFOOT,
  TH,
  THEAD,
  TIME,
  TITLE,
  TR,
  U,
  UL,
  VAR,
  VIDEO,

  CUSTOM,
};

// Length-bucketed big-endian packed ASCII keys for all 123 known HTML tags of length 1..8
// (sorted strictly increasing within each length bucket; the 2 length-10 tags BLOCKQUOTE
// and FIGCAPTION are checked directly). Key for bytes b[0..len) is sum_{i=0..len-1} b[i] << (8*(len-1-i)).
static const uint64_t TAG_KEYS[123] = {
  // len = 1 (7 tags: [0..7))
  0x0000000000000041ULL, // A
  0x0000000000000042ULL, // B
  0x0000000000000049ULL, // I
  0x0000000000000050ULL, // P
  0x0000000000000051ULL, // Q
  0x0000000000000053ULL, // S
  0x0000000000000055ULL, // U
  // len = 2 (21 tags: [7..28))
  0x0000000000004252ULL, // BR
  0x0000000000004444ULL, // DD
  0x000000000000444cULL, // DL
  0x0000000000004454ULL, // DT
  0x000000000000454dULL, // EM
  0x0000000000004831ULL, // H1
  0x0000000000004832ULL, // H2
  0x0000000000004833ULL, // H3
  0x0000000000004834ULL, // H4
  0x0000000000004835ULL, // H5
  0x0000000000004836ULL, // H6
  0x0000000000004852ULL, // HR
  0x0000000000004c49ULL, // LI
  0x0000000000004f4cULL, // OL
  0x0000000000005242ULL, // RB
  0x0000000000005250ULL, // RP
  0x0000000000005254ULL, // RT
  0x0000000000005444ULL, // TD
  0x0000000000005448ULL, // TH
  0x0000000000005452ULL, // TR
  0x000000000000554cULL, // UL
  // len = 3 (18 tags: [28..46))
  0x0000000000424449ULL, // BDI
  0x000000000042444fULL, // BDO
  0x0000000000434f4cULL, // COL
  0x000000000044454cULL, // DEL
  0x000000000044464eULL, // DFN
  0x0000000000444956ULL, // DIV
  0x0000000000494d47ULL, // IMG
  0x0000000000494e53ULL, // INS
  0x00000000004b4244ULL, // KBD
  0x00000000004d4150ULL, // MAP
  0x00000000004e4156ULL, // NAV
  0x0000000000505245ULL, // PRE
  0x0000000000525443ULL, // RTC
  0x0000000000535542ULL, // SUB
  0x0000000000535550ULL, // SUP
  0x0000000000535647ULL, // SVG
  0x0000000000564152ULL, // VAR
  0x0000000000574252ULL, // WBR
  // len = 4 (21 tags: [46..67))
  0x0000000041424252ULL, // ABBR
  0x0000000041524541ULL, // AREA
  0x0000000042415345ULL, // BASE
  0x00000000424f4459ULL, // BODY
  0x0000000043495445ULL, // CITE
  0x00000000434f4445ULL, // CODE
  0x0000000044415441ULL, // DATA
  0x00000000464f524dULL, // FORM
  0x0000000048454144ULL, // HEAD
  0x0000000048544d4cULL, // HTML
  0x000000004c494e4bULL, // LINK
  0x000000004d41494eULL, // MAIN
  0x000000004d41524bULL, // MARK
  0x000000004d415448ULL, // MATH
  0x000000004d454e55ULL, // MENU
  0x000000004d455441ULL, // META
  0x0000000052554259ULL, // RUBY
  0x0000000053414d50ULL, // SAMP
  0x00000000534c4f54ULL, // SLOT
  0x000000005350414eULL, // SPAN
  0x0000000054494d45ULL, // TIME
  // len = 5 (18 tags: [67..85))
  0x0000004153494445ULL, // ASIDE
  0x000000415544494fULL, // AUDIO
  0x000000454d424544ULL, // EMBED
  0x0000004652414d45ULL, // FRAME
  0x000000494d414745ULL, // IMAGE
  0x000000494e505554ULL, // INPUT
  0x0000004c4142454cULL, // LABEL
  0x0000004d45544552ULL, // METER
  0x000000504152414dULL, // PARAM
  0x000000534d414c4cULL, // SMALL
  0x0000005354594c45ULL, // STYLE
  0x0000005441424c45ULL, // TABLE
  0x00000054424f4459ULL, // TBODY
  0x00000054464f4f54ULL, // TFOOT
  0x0000005448454144ULL, // THEAD
  0x0000005449544c45ULL, // TITLE
  0x000000545241434bULL, // TRACK
  0x000000564944454fULL, // VIDEO
  // len = 6 (18 tags: [85..103))
  0x0000425554544f4eULL, // BUTTON
  0x000043414e564153ULL, // CANVAS
  0x00004449414c4f47ULL, // DIALOG
  0x0000464947555245ULL, // FIGURE
  0x0000464f4f544552ULL, // FOOTER
  0x0000484541444552ULL, // HEADER
  0x00004847524f5550ULL, // HGROUP
  0x0000494652414d45ULL, // IFRAME
  0x00004b455947454eULL, // KEYGEN
  0x00004c4547454e44ULL, // LEGEND
  0x00004e4558544944ULL, // NEXTID
  0x00004f424a454354ULL, // OBJECT
  0x00004f5054494f4eULL, // OPTION
  0x00004f5554505554ULL, // OUTPUT
  0x0000534352495054ULL, // SCRIPT
  0x000053454c454354ULL, // SELECT
  0x0000534f55524345ULL, // SOURCE
  0x00005354524f4e47ULL, // STRONG
  // len = 7 (10 tags: [103..113))
  0x0041444452455353ULL, // ADDRESS
  0x0041525449434c45ULL, // ARTICLE
  0x004247534f554e44ULL, // BGSOUND
  0x0043415054494f4eULL, // CAPTION
  0x00434f4d4d414e44ULL, // COMMAND
  0x0044455441494c53ULL, // DETAILS
  0x004953494e444558ULL, // ISINDEX
  0x0050494354555245ULL, // PICTURE
  0x0053454354494f4eULL, // SECTION
  0x0053554d4d415259ULL, // SUMMARY
  // len = 8 (10 tags: [113..123))
  0x42415345464f4e54ULL, // BASEFONT
  0x434f4c47524f5550ULL, // COLGROUP
  0x444154414c495354ULL, // DATALIST
  0x4649454c44534554ULL, // FIELDSET
  0x4d454e554954454dULL, // MENUITEM
  0x4e4f534352495054ULL, // NOSCRIPT
  0x4f505447524f5550ULL, // OPTGROUP
  0x50524f4752455353ULL, // PROGRESS
  0x54454d504c415445ULL, // TEMPLATE
  0x5445585441524541ULL, // TEXTAREA
};

static const uint8_t TAG_VALS[123] = {
  A, B, I, P, Q, S, U,
  BR, DD, DL, DT, EM, H1, H2, H3, H4, H5, H6, HR, LI, OL, RB, RP, RT, TD, TH, TR, UL,
  BDI, BDO, COL, DEL, DFN, DIV, IMG, INS, KBD, MAP, NAV, PRE, RTC, SUB, SUP, SVG, VAR, WBR,
  ABBR, AREA, BASE, BODY, CITE, CODE, DATA, FORM, HEAD, HTML, LINK, MAIN, MARK, MATH, MENU, META, RUBY, SAMP, SLOT, SPAN, TIME,
  ASIDE, AUDIO, EMBED, FRAME, IMAGE, INPUT, LABEL, METER, PARAM, SMALL, STYLE, TABLE, TBODY, TFOOT, THEAD, TITLE, TRACK, VIDEO,
  BUTTON, CANVAS, DIALOG, FIGURE, FOOTER, HEADER, HGROUP, IFRAME, KEYGEN, LEGEND, NEXTID, OBJECT, OPTION, OUTPUT, SCRIPT, SELECT, SOURCE, STRONG,
  ADDRESS, ARTICLE, BGSOUND, CAPTION, COMMAND, DETAILS, ISINDEX, PICTURE, SECTION, SUMMARY,
  BASEFONT, COLGROUP, DATALIST, FIELDSET, MENUITEM, NOSCRIPT, OPTGROUP, PROGRESS, TEMPLATE, TEXTAREA,
};

static const uint8_t TAG_LEN_OFFSETS[10] = {0, 0, 7, 28, 46, 67, 85, 103, 113, 123};

// 128-bit bitmask of the 26 TagType values not allowed inside <p>:
// HR(9), ADDRESS(26), ARTICLE(27), ASIDE(28), BLOCKQUOTE(33), DETAILS(45), DIV(48),
// DL(49), FIELDSET(52), FIGCAPTION(53), FIGURE(54), FOOTER(55), FORM(56), H1..H6(57..62),
// HEADER(64), MAIN(74), NAV(80), OL(83), P(87), PRE(89), SECTION(100).
// Bit i is set in P_DISALLOWED_LO for i < 64, and bit (i - 64) in P_DISALLOWED_HI for 64 <= i < 128.
static const uint64_t P_DISALLOWED_LO = 0x7ff320021c000200ULL;
static const uint64_t P_DISALLOWED_HI = 0x0000001002890401ULL;

static inline uint64_t pack_tag_key(const char *name, size_t len) {
  const unsigned char *b = reinterpret_cast<const unsigned char *>(name);
  switch (len) {
    case 1:
      return static_cast<uint64_t>(b[0]);
    case 2:
      return (static_cast<uint64_t>(b[0]) << 8) | static_cast<uint64_t>(b[1]);
    case 3:
      return (static_cast<uint64_t>(b[0]) << 16) |
             (static_cast<uint64_t>(b[1]) << 8) |
             static_cast<uint64_t>(b[2]);
    case 4:
      return (static_cast<uint64_t>(b[0]) << 24) |
             (static_cast<uint64_t>(b[1]) << 16) |
             (static_cast<uint64_t>(b[2]) << 8) |
             static_cast<uint64_t>(b[3]);
    case 5:
      return (static_cast<uint64_t>(b[0]) << 32) |
             (static_cast<uint64_t>(b[1]) << 24) |
             (static_cast<uint64_t>(b[2]) << 16) |
             (static_cast<uint64_t>(b[3]) << 8) |
             static_cast<uint64_t>(b[4]);
    case 6:
      return (static_cast<uint64_t>(b[0]) << 40) |
             (static_cast<uint64_t>(b[1]) << 32) |
             (static_cast<uint64_t>(b[2]) << 24) |
             (static_cast<uint64_t>(b[3]) << 16) |
             (static_cast<uint64_t>(b[4]) << 8) |
             static_cast<uint64_t>(b[5]);
    case 7:
      return (static_cast<uint64_t>(b[0]) << 48) |
             (static_cast<uint64_t>(b[1]) << 40) |
             (static_cast<uint64_t>(b[2]) << 32) |
             (static_cast<uint64_t>(b[3]) << 24) |
             (static_cast<uint64_t>(b[4]) << 16) |
             (static_cast<uint64_t>(b[5]) << 8) |
             static_cast<uint64_t>(b[6]);
    default:
      return (static_cast<uint64_t>(b[0]) << 56) |
             (static_cast<uint64_t>(b[1]) << 48) |
             (static_cast<uint64_t>(b[2]) << 40) |
             (static_cast<uint64_t>(b[3]) << 32) |
             (static_cast<uint64_t>(b[4]) << 24) |
             (static_cast<uint64_t>(b[5]) << 16) |
             (static_cast<uint64_t>(b[6]) << 8) |
             static_cast<uint64_t>(b[7]);
  }
}

static inline TagType tag_type_for_name(const char *name, size_t len) {
  if (len == 0 || len == 9 || len > 10) {
    return CUSTOM;
  }
  if (len == 10) {
    if (std::memcmp(name, "BLOCKQUOTE", 10) == 0) return BLOCKQUOTE;
    if (std::memcmp(name, "FIGCAPTION", 10) == 0) return FIGCAPTION;
    return CUSTOM;
  }

  uint64_t key = pack_tag_key(name, len);
  size_t lo = TAG_LEN_OFFSETS[len];
  size_t hi = TAG_LEN_OFFSETS[len + 1];
  while (lo < hi) {
    size_t mid = lo + ((hi - lo) >> 1);
    uint64_t cur = TAG_KEYS[mid];
    if (cur == key) {
      return static_cast<TagType>(TAG_VALS[mid]);
    }
    if (cur < key) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  return CUSTOM;
}

struct Tag {
  TagType type;
  string custom_tag_name;

  // This default constructor is used in the case where there is not enough space
  // in the serialization buffer to store all of the tags. In that case, tags
  // that cannot be serialized will be treated as having an unknown type. These
  // tags will be closed via implicit end tags regardless of the next closing
  // tag is encountered.
  Tag() : type(END_OF_VOID_TAGS) {}

  explicit Tag(TagType type) : type(type) {}

  Tag(TagType type, const string &name) : type(type), custom_tag_name(name) {}

  Tag(TagType type, const char *name, size_t len) : type(type), custom_tag_name(name, len) {}

  bool operator==(const Tag &other) const {
    if (type != other.type) return false;
    if (type == CUSTOM && custom_tag_name != other.custom_tag_name) return false;
    return true;
  }

  inline bool matches(TagType other_type, const char *name, size_t len) const {
    if (type != other_type) return false;
    if (type == CUSTOM) {
      return custom_tag_name.size() == len &&
             (len == 0 || std::memcmp(custom_tag_name.data(), name, len) == 0);
    }
    return true;
  }

  inline bool is_void() const {
    return type < END_OF_VOID_TAGS;
  }

  inline bool can_contain(TagType child) const {
    switch (type) {
      case LI: return child != LI;

      case DT:
      case DD:
        return child != DT && child != DD;

      case P: {
        unsigned idx = static_cast<unsigned>(child);
        if (idx < 64) return ((P_DISALLOWED_LO >> idx) & 1ULL) == 0;
        if (idx < 128) return ((P_DISALLOWED_HI >> (idx - 64)) & 1ULL) == 0;
        return true;
      }

      case COLGROUP:
        return child == COL;

      case RB:
      case RT:
      case RP:
        return child != RB && child != RT && child != RP;

      case OPTGROUP:
        return child != OPTGROUP;

      case TR:
        return child != TR;

      case TD:
      case TH:
        return child != TD && child != TH && child != TR;

      default:
        return true;
    }
  }

  inline bool can_contain(const Tag &tag) const {
    return can_contain(tag.type);
  }

  static inline Tag for_name(const string &name) {
    TagType type = tag_type_for_name(name.data(), name.size());
    if (type != CUSTOM) {
      return Tag(type);
    }
    return Tag(CUSTOM, name);
  }
};
