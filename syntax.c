#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "syntax.h"

#define HLDB_ENTRIES 8

static char *C_HL_extensions[] = {".c", ".h", ".cpp", ".hpp", ".cc", ".cxx", ".hh", ".c++", ".ino", NULL};
static char *C_HL_keywords[] = {
    "switch", "if", "while", "for", "break", "continue", "return",
    "else", "struct", "union", "typedef", "static", "enum", "class",
    "case", "default", "goto",
    "int|", "long|", "double|", "float|", "char|", "unsigned|",
    "signed|", "void|", "short|", "auto|", "const|", "extern|",
    "register|", "volatile|", "sizeof", "do|", NULL
};

static char *PY_HL_extensions[] = {".py", ".pyw", ".pyx", ".pxd", NULL};
static char *PY_HL_keywords[] = {
    "and", "as", "assert", "break", "class", "continue", "def",
    "del", "elif", "else", "except", "finally", "for", "from",
    "global", "if", "import", "in", "is", "lambda", "nonlocal",
    "not", "or", "pass", "raise", "return", "try", "while",
    "with", "yield",
    "False|", "None|", "True|", "self|",
    "int|", "float|", "str|", "list|", "dict|", "tuple|", "set|",
    "bool|", "bytes|", "type|", "object|",
    "print|", "len|", "range|", "open|", "input|", "isinstance|",
    "getattr|", "setattr|", "hasattr|", "super|", "type|",
    "abs|", "all|", "any|", "bin|", "bool|", "chr|", "dir|",
    "divmod|", "enumerate|", "eval|", "exec|", "filter|", "format|",
    "frozenset|", "globals|", "hash|", "hex|", "id|", "isinstance|",
    "iter|", "locals|", "map|", "max|", "min|", "next|", "oct|",
    "ord|", "pow|", "repr|", "reversed|", "round|", "slice|",
    "sorted|", "sum|", "vars|", "zip|", NULL
};

static char *JS_HL_extensions[] = {".js", ".jsx", ".ts", ".tsx", ".mjs", ".cjs", NULL};
static char *JS_HL_keywords[] = {
    "break", "case", "catch", "class", "const", "continue",
    "debugger", "default", "delete", "do", "else", "enum",
    "export", "extends", "finally", "for", "function", "if",
    "import", "in", "instanceof", "let", "new", "of",
    "return", "super", "switch", "this", "throw", "try",
    "typeof", "var", "void", "while", "with", "yield",
    "async", "await",
    "null|", "undefined|", "true|", "false|", "NaN|",
    "Infinity|",
    "Number|", "String|", "Boolean|", "Array|", "Object|",
    "Function|", "Map|", "Set|", "Promise|", "Symbol|",
    "Error|", "RegExp|", "JSON|", "Math|", "Date|",
    "console|", "window|", "document|", NULL
};

static char *JAVA_HL_extensions[] = {".java", NULL};
static char *JAVA_HL_keywords[] = {
    "abstract", "assert", "boolean", "break", "byte", "case",
    "catch", "char", "class", "continue", "default", "do",
    "double", "else", "enum", "extends", "final", "finally",
    "float", "for", "if", "implements", "import", "instanceof",
    "int", "interface", "long", "native", "new", "package",
    "private", "protected", "public", "return", "short", "static",
    "strictfp", "super", "switch", "synchronized", "this", "throw",
    "throws", "transient", "try", "void", "volatile", "while",
    "String|", "Integer|", "Boolean|", "Object|", "List|",
    "Map|", "Set|", "ArrayList|", "HashMap|", "System|",
    "true|", "false|", "null|", NULL
};

static char *GO_HL_extensions[] = {".go", NULL};
static char *GO_HL_keywords[] = {
    "break", "case", "chan", "const", "continue", "default",
    "defer", "else", "fallthrough", "for", "func", "go", "goto",
    "if", "import", "interface", "map", "package", "range",
    "return", "select", "struct", "switch", "type", "var",
    "int|", "int8|", "int16|", "int32|", "int64|",
    "uint|", "uint8|", "uint16|", "uint32|", "uint64|",
    "float32|", "float64|", "complex64|", "complex128|",
    "byte|", "rune|", "string|", "bool|", "error|",
    "nil|", "true|", "false|",
    "make|", "len|", "cap|", "append|", "copy|", "delete|",
    "new|", "close|", "panic|", "recover|", "print|", "println|",
    NULL
};

static char *RUST_HL_extensions[] = {".rs", NULL};
static char *RUST_HL_keywords[] = {
    "as", "break", "const", "continue", "crate", "else", "enum",
    "extern", "false", "fn", "for", "if", "impl", "in", "let",
    "loop", "match", "mod", "move", "mut", "pub", "ref", "return",
    "self", "Self", "static", "struct", "super", "trait", "true",
    "type", "unsafe", "use", "where", "while", "async", "await",
    "dyn",
    "i8|", "i16|", "i32|", "i64|", "i128|", "isize|",
    "u8|", "u16|", "u32|", "u64|", "u128|", "usize|",
    "f32|", "f64|", "bool|", "char|", "str|", "String|",
    "Vec|", "Option|", "Result|", "Box|", "Rc|", "Arc|",
    "HashMap|", "HashSet|", "None|", "Some|", "Ok|", "Err|",
    "println|", "println!|", "format!|", "vec!|", "panic!|",
    "assert!|", "assert_eq!|", "derive|", "macro_rules!|",
    NULL
};

static char *SH_HL_extensions[] = {".sh", ".bash", ".zsh", ".fish", NULL};
static char *SH_HL_keywords[] = {
    "if", "then", "else", "elif", "fi", "case", "esac", "for",
    "while", "until", "do", "done", "in", "function",
    "echo|", "exit|", "return|", "source|", "export|",
    "local|", "readonly|", "unset|", "declare|", "typeset|",
    "eval|", "exec|", "cd|", "pwd|", "ls|", "mkdir|",
    "rm|", "cp|", "mv|", "cat|", "grep|", "sed|", "awk|",
    "test|", "shift|", "trap|", "set|", "unset|", "alias|",
    NULL
};

static char *HTML_HL_extensions[] = {".html", ".htm", ".xml", ".svg", NULL};
static char *HTML_HL_keywords[] = {
    "html", "head", "body", "div", "span", "p", "a", "img",
    "ul", "ol", "li", "table", "tr", "td", "th", "form",
    "input", "button", "select", "option", "textarea", "label",
    "h1", "h2", "h3", "h4", "h5", "h6", "section", "article",
    "nav", "header", "footer", "main", "aside", "figure",
    "figcaption", "video", "audio", "canvas", "script", "style",
    "link", "meta", "title", "br", "hr", "strong", "em",
    "code", "pre", "blockquote", "iframe", NULL
};

SyntaxRegistry *syntaxInit(void) {
    SyntaxRegistry *reg = (SyntaxRegistry *)calloc(1, sizeof(SyntaxRegistry));
    reg->capacity = HLDB_ENTRIES;
    reg->syntaxes = (EditorSyntax *)calloc((size_t)reg->capacity,
                                           sizeof(EditorSyntax));
    reg->count = 0;

    EditorSyntax s;

    s.filetype = "C/C++";
    s.filematch = C_HL_extensions;
    s.keywords = C_HL_keywords;
    s.singleline_comment_start = "//";
    s.multiline_comment_start = "/*";
    s.multiline_comment_end = "*/";
    s.flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS;
    reg->syntaxes[reg->count++] = s;

    s.filetype = "Python";
    s.filematch = PY_HL_extensions;
    s.keywords = PY_HL_keywords;
    s.singleline_comment_start = "#";
    s.multiline_comment_start = "\"\"\"";
    s.multiline_comment_end = "\"\"\"";
    s.flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS;
    reg->syntaxes[reg->count++] = s;

    s.filetype = "JavaScript/TypeScript";
    s.filematch = JS_HL_extensions;
    s.keywords = JS_HL_keywords;
    s.singleline_comment_start = "//";
    s.multiline_comment_start = "/*";
    s.multiline_comment_end = "*/";
    s.flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS;
    reg->syntaxes[reg->count++] = s;

    s.filetype = "Java";
    s.filematch = JAVA_HL_extensions;
    s.keywords = JAVA_HL_keywords;
    s.singleline_comment_start = "//";
    s.multiline_comment_start = "/*";
    s.multiline_comment_end = "*/";
    s.flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS;
    reg->syntaxes[reg->count++] = s;

    s.filetype = "Go";
    s.filematch = GO_HL_extensions;
    s.keywords = GO_HL_keywords;
    s.singleline_comment_start = "//";
    s.multiline_comment_start = "/*";
    s.multiline_comment_end = "*/";
    s.flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS;
    reg->syntaxes[reg->count++] = s;

    s.filetype = "Rust";
    s.filematch = RUST_HL_extensions;
    s.keywords = RUST_HL_keywords;
    s.singleline_comment_start = "//";
    s.multiline_comment_start = "/*";
    s.multiline_comment_end = "*/";
    s.flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS;
    reg->syntaxes[reg->count++] = s;

    s.filetype = "Shell";
    s.filematch = SH_HL_extensions;
    s.keywords = SH_HL_keywords;
    s.singleline_comment_start = "#";
    s.multiline_comment_start = NULL;
    s.multiline_comment_end = NULL;
    s.flags = HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS;
    reg->syntaxes[reg->count++] = s;

    s.filetype = "HTML/XML";
    s.filematch = HTML_HL_extensions;
    s.keywords = HTML_HL_keywords;
    s.singleline_comment_start = "<!--";
    s.multiline_comment_start = "<!--";
    s.multiline_comment_end = "-->";
    s.flags = HL_HIGHLIGHT_STRINGS;
    reg->syntaxes[reg->count++] = s;

    reg->current = NULL;
    reg->last_syntax_name = NULL;
    return reg;
}

void syntaxFree(SyntaxRegistry *reg) {
    if (!reg) return;
    free(reg->syntaxes);
    free(reg->last_syntax_name);
    free(reg);
}

int is_separator(int c) {
    return isspace(c) || c == '\0' || strchr(",.()+-/*=~%<>[]{};:!&|^?\"'`", c) != NULL;
}

static void syntaxUpdateRow(EditorRow *row, EditorSyntax *syn) {
    if (!syn) {
        memset(row->hl, HL_NORMAL, (size_t)row->rsize);
        return;
    }

    unsigned char *hl = row->hl;
    int prev_sep = 1;
    int in_string = 0;
    int in_char = 0;
    char string_char = 0;
    int prev_hl = (row->idx > 0) ? HL_NORMAL : 0;

    memset(hl, HL_NORMAL, (size_t)row->rsize);

    if (syn->multiline_comment_start && syn->multiline_comment_end) {
        int mlc = (int)strlen(syn->multiline_comment_start);
        int mle = (int)strlen(syn->multiline_comment_end);
        if (row->idx > 0) {
            prev_hl = row[-1].hl_open_comment;
        }
    }

    int scs_len = syn->singleline_comment_start
                      ? (int)strlen(syn->singleline_comment_start)
                      : 0;
    int mcs_len = syn->multiline_comment_start
                      ? (int)strlen(syn->multiline_comment_start)
                      : 0;
    int mce_len = syn->multiline_comment_end
                      ? (int)strlen(syn->multiline_comment_end)
                      : 0;

    int i = 0;
    while (i < row->rsize) {
        char c = row->render[i];
        int this_hl = prev_hl;

        if (prev_hl == HL_MLCOMMENT) {
            if (mce_len && i + mce_len <= row->rsize &&
                strncmp(&row->render[i], syn->multiline_comment_end,
                        (size_t)mce_len) == 0) {
                for (int j = 0; j < mce_len; j++) hl[i + j] = HL_MLCOMMENT;
                i += mce_len;
                prev_hl = HL_NORMAL;
                prev_sep = 1;
                continue;
            }
            hl[i] = HL_MLCOMMENT;
            i++;
            continue;
        }

        if (in_string) {
            hl[i] = HL_STRING;
            if (c == '\\' && i + 1 < row->rsize) {
                hl[i + 1] = HL_STRING;
                i += 2;
                continue;
            }
            if (c == string_char || (in_char && c == '\'')) {
                in_string = 0;
                in_char = 0;
            }
            i++;
            prev_sep = 1;
            continue;
        }

        if (syn->singleline_comment_start && !in_string &&
            scs_len && i + scs_len <= row->rsize &&
            strncmp(&row->render[i], syn->singleline_comment_start,
                    (size_t)scs_len) == 0) {
            memset(&hl[i], HL_COMMENT, (size_t)(row->rsize - i));
            break;
        }

        if (syn->multiline_comment_start && syn->multiline_comment_end &&
            !in_string && mcs_len && i + mcs_len <= row->rsize &&
            strncmp(&row->render[i], syn->multiline_comment_start,
                    (size_t)mcs_len) == 0) {
            for (int j = 0; j < mcs_len; j++) hl[i + j] = HL_MLCOMMENT;
            i += mcs_len;
            prev_hl = HL_MLCOMMENT;
            prev_sep = 1;
            continue;
        }

        if (syn->flags & HL_HIGHLIGHT_STRINGS) {
            if (c == '"' || c == '\'') {
                in_string = 1;
                in_char = (c == '\'');
                string_char = c;
                hl[i] = HL_STRING;
                i++;
                prev_sep = 1;
                continue;
            }
        }

        if (syn->flags & HL_HIGHLIGHT_NUMBERS) {
            if ((isdigit(c) && (prev_sep || prev_hl == HL_NUMBER)) ||
                (c == '.' && prev_hl == HL_NUMBER)) {
                hl[i] = HL_NUMBER;
                i++;
                prev_hl = HL_NUMBER;
                prev_sep = 0;
                continue;
            }
        }

        if (c == '#' && syn->singleline_comment_start &&
            syn->singleline_comment_start[0] == '#' && prev_sep) {
            if (row->idx == 0 || row->rsize == 0 || prev_sep) {
                memset(&hl[i], HL_PREPROC, (size_t)(row->rsize - i));
                break;
            }
        }

        if (prev_sep) {
            int kwlen = 0;
            for (int j = 0; syn->keywords[j]; j++) {
                int klen = 0;
                const char *kw = syn->keywords[j];
                while (kw[klen] && kw[klen] != '|') klen++;
                int is_type = (kw[klen] == '|');
                if (klen && i + klen <= row->rsize &&
                    strncmp(&row->render[i], kw, (size_t)klen) == 0 &&
                    (i + klen >= row->rsize ||
                     is_separator((unsigned char)row->render[i + klen]))) {
                    kwlen = klen;
                    this_hl = is_type ? HL_TYPE : HL_KEYWORD1;
                    break;
                }
            }
            if (kwlen > 0) {
                memset(&hl[i], this_hl, (size_t)kwlen);
                i += kwlen;
                prev_hl = this_hl;
                prev_sep = 0;
                continue;
            }
        }

        if (c == '(' || c == ')' || c == '{' || c == '}' ||
            c == '[' || c == ']') {
            hl[i] = HL_OPERATOR;
            i++;
            prev_sep = is_separator(c);
            continue;
        }

        prev_sep = is_separator((unsigned char)c);
        i++;
    }

    row->hl_open_comment = prev_hl;
}

void syntaxSelectHighlight(SyntaxRegistry *reg, EditorBuffer *buf) {
    if (!buf->filename) {
        reg->current = NULL;
        free(reg->last_syntax_name);
        reg->last_syntax_name = NULL;
        return;
    }

    const char *ext = strrchr(buf->filename, '.');
    if (!ext) {
        reg->current = NULL;
        return;
    }

    for (int i = 0; i < reg->count; i++) {
        EditorSyntax *s = &reg->syntaxes[i];
        for (int j = 0; s->filematch[j]; j++) {
            if (strcmp(ext, s->filematch[j]) == 0) {
                reg->current = s;
                free(reg->last_syntax_name);
                reg->last_syntax_name = _strdup(s->filetype);
                goto highlight_all;
            }
        }
    }

    reg->current = NULL;
    free(reg->last_syntax_name);
    reg->last_syntax_name = NULL;
    return;

highlight_all:
    for (int i = 0; i < buf->count; i++) {
        syntaxUpdateRow(&buf->rows[i], reg->current);
    }
}

void syntaxUpdateHighlight(SyntaxRegistry *reg, EditorRow *row) {
    syntaxUpdateRow(row, reg->current);
}

int syntaxToColor(HlColor hl) {
    switch (hl) {
        case HL_NUMBER:     return 31;
        case HL_MATCH:      return 34;
        case HL_STRING:     return 32;
        case HL_COMMENT:
        case HL_MLCOMMENT:  return 90;
        case HL_KEYWORD1:   return 33;
        case HL_KEYWORD2:   return 36;
        case HL_TYPE:       return 34;
        case HL_PREPROC:    return 35;
        case HL_FUNCTION:   return 34;
        case HL_CONSTANT:   return 31;
        case HL_OPERATOR:   return 37;
        case HL_SEARCH_MATCH: return 44;
        case HL_ERROR:      return 41;
        default:            return 37;
    }
}
