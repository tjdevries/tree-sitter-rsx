//! This crate provides rsx language support for the [tree-sitter][] parsing library.
//!
//! Typically, you will use the [language][language func] function to add this language to a
//! tree-sitter [Parser][], and then use the parser to parse some code:
//!
//! ```
//! let code = "";
//! let mut parser = tree_sitter::Parser::new();
//! parser.set_language(tree_sitter_rsx::language()).expect("Error loading rsx grammar");
//! let tree = parser.parse(code, None).unwrap();
//! ```
//!
//! [Language]: https://docs.rs/tree-sitter/*/tree_sitter/struct.Language.html
//! [language func]: fn.language.html
//! [Parser]: https://docs.rs/tree-sitter/*/tree_sitter/struct.Parser.html
//! [tree-sitter]: https://tree-sitter.github.io/

use tree_sitter::Language;

extern "C" {
    fn tree_sitter_rsx() -> Language;
}

/// Get the tree-sitter [Language][] for this grammar.
///
/// [Language]: https://docs.rs/tree-sitter/*/tree_sitter/struct.Language.html
pub fn language() -> Language {
    unsafe { tree_sitter_rsx() }
}

/// The content of the [`node-types.json`][] file for this grammar.
///
/// [`node-types.json`]: https://tree-sitter.github.io/tree-sitter/using-parsers#static-node-types
pub const NODE_TYPES: &'static str = include_str!("../../src/node-types.json");

// Uncomment these to include any queries that this grammar contains

// pub const HIGHLIGHTS_QUERY: &'static str = include_str!("../../queries/highlights.scm");
// pub const INJECTIONS_QUERY: &'static str = include_str!("../../queries/injections.scm");
// pub const LOCALS_QUERY: &'static str = include_str!("../../queries/locals.scm");
// pub const TAGS_QUERY: &'static str = include_str!("../../queries/tags.scm");

#[cfg(test)]
mod tests {
    use tree_sitter::Parser;

    fn parse_rsx(src: &str) -> tree_sitter::Tree {
        let mut parser = Parser::new();
        parser
            .set_language(super::language())
            .expect("Error loading rsx language");
        parser.parse(src, None).expect("parse returned None")
    }

    #[test]
    fn test_can_load_grammar() {
        let mut parser = Parser::new();
        parser
            .set_language(super::language())
            .expect("Error loading rsx language");
    }

    #[test]
    fn test_implicit_end_tags_and_p_containment() {
        // <div> (lo mask) and <section> (hi mask) close <p> implicitly; <span> does not.
        let t_div = parse_rsx("<p>one<div>two</div>");
        assert!(!t_div.root_node().has_error());
        assert_eq!(t_div.root_node().child_count(), 2);

        let t_sec = parse_rsx("<p>one<section>two</section>");
        assert!(!t_sec.root_node().has_error());
        assert_eq!(t_sec.root_node().child_count(), 2);

        let t_hr = parse_rsx("<p>one<hr>two");
        assert!(!t_hr.root_node().has_error());
        assert!(t_hr.root_node().child_count() >= 2);

        let t_span = parse_rsx("<p>one<span>two</span></p>");
        assert!(!t_span.root_node().has_error());
        assert_eq!(t_span.root_node().child_count(), 1);

        // <li>, <dt>/<dd>, <tr>/<td>, void <br>
        let t_list = parse_rsx("<ul><li>a<li>b</ul>");
        assert!(!t_list.root_node().has_error());

        let t_dl = parse_rsx("<dl><dt>k<dd>v</dl>");
        assert!(!t_dl.root_node().has_error());

        let t_tbl = parse_rsx("<table><tr><td>1<td>2<tr><th>3</table>");
        assert!(!t_tbl.root_node().has_error());

        let t_void = parse_rsx("<div><br><span>ok</span></div>");
        assert!(!t_void.root_node().has_error());
    }

    #[test]
    fn test_custom_tags_and_long_names() {
        let t_short = parse_rsx("<MyComponent><NineChars><Blockquotf>x</Blockquotf></NineChars></MyComponent>");
        assert!(!t_short.root_node().has_error());

        let long_tag = "VeryLongCustomRsxComponentNameExceeding32Bytes";
        let src = format!("<{}><span>hi</span></{}>", long_tag, long_tag);
        let t_long = parse_rsx(&src);
        assert!(!t_long.root_node().has_error());
        assert!(!t_long.root_node().to_sexp().contains("erroneous_end_tag"));

        let bad_long = format!("<{}></{}X>", long_tag, long_tag);
        let t_bad = parse_rsx(&bad_long);
        assert!(t_bad.root_node().to_sexp().contains("erroneous_end_tag"));
    }

    #[test]
    fn test_raw_text_script_and_style() {
        let t_script = parse_rsx("<script>let x = \"<div>\";</SCRIPT>");
        assert!(!t_script.root_node().has_error());
        assert!(t_script.root_node().to_sexp().contains("raw_text"));

        let t_style = parse_rsx("<Style>.a > .b { color: red; }</style>");
        assert!(!t_style.root_node().has_error());
        assert!(t_style.root_node().to_sexp().contains("raw_text"));
    }

    #[test]
    fn test_length_boundaries_and_known_tags() {
        let normal_tags = [
            "a", "P", "em", "H1", "div", "Span", "table", "Button",
            "section", "textarea", "blockquote", "FigCaption",
        ];
        for tag in &normal_tags {
            let src = format!("<{}>ok</{}>", tag, tag);
            let t = parse_rsx(&src);
            assert!(!t.root_node().has_error(), "failed for tag {}", tag);
            assert!(!t.root_node().to_sexp().contains("erroneous_end_tag"), "erroneous end for {}", tag);
        }
        // Confirm blockquote & figcaption still close <p> (length-10 lookup hits)
        let t_bq = parse_rsx("<p>a<blockquote>b</blockquote>");
        assert!(!t_bq.root_node().has_error());
        assert_eq!(t_bq.root_node().child_count(), 2);

        let t_fc = parse_rsx("<p>a<figcaption>b</figcaption>");
        assert!(!t_fc.root_node().has_error());
        assert_eq!(t_fc.root_node().child_count(), 2);
    }
}
