//! 英単語の一覧と、ローマ字との見分け。

use std::sync::OnceLock;

/// JMdict の英語訳にある4文字以上の単語 (`scripts/build_english_words.py`)。
const DICTIONARY: &str = include_str!("../../data/english_words.txt");

/// 単独で打ったら英語とみなす語。
const KNOWN: &[&str] = &[
    "api", "app", "application", "arch", "array", "async", "await",
    "bash", "binary", "bool", "branch", "build", "bug", "cache",
    "chat", "chrome", "class", "cli", "clone", "code", "commit",
    "config", "const", "css", "cursor", "data", "date", "debug",
    "dev", "diff", "dns", "docker", "docs", "edit", "email", "enum",
    "error", "export", "false", "fcitx", "file", "filter", "float",
    "font", "fork", "function", "git", "github", "gpu", "graph",
    "gui", "hello", "html", "http", "https", "hyprland", "id",
    "image", "import", "input", "int", "issue", "java", "javascript",
    "json", "key", "keyword", "linux", "llm", "log", "loop", "mac",
    "main", "map", "markdown", "merge", "method", "model", "module",
    "name", "node", "npm", "null", "object", "omarchy", "os",
    "output", "package", "param", "patch", "path", "pdf", "plugin",
    "pr", "print", "push", "python", "query", "queue", "ram", "read",
    "record", "ref", "repo", "request", "return", "rust", "save",
    "script", "sdk", "server", "shell", "sql", "ssh", "ssd",
    "static", "status", "string", "struct", "style", "test", "text",
    "theme", "thread", "time", "toml", "tool", "tui", "type", "ui",
    "undefined", "url", "usb", "user", "value", "var", "variable",
    "vim", "vpn", "wayland", "web", "wifi", "wiki", "window", "word",
    "world", "yaml", "yes", "zenz", "zstd",
    // 固有名と、辞書にない技術用語
    "android", "anthropic", "aws", "backend", "browser", "button", "changelog",
    "chatgpt", "claude", "cloudflare", "cmake", "codex", "csv", "discord",
    "ffmpeg", "figma", "firebase", "firefox", "frontend", "gemini", "ghostty", "gif", "gitlab",
    "gmail", "golang", "google", "graphql", "homebrew", "instagram", "ios",
    "ipad", "iphone", "jpg", "kotlin",
    "kitty", "kubernetes", "localhost", "macbook", "macos", "mcp", "mysql", "neovim",
    "nextjs", "nodejs", "notion", "npx", "oauth", "openai", "png",
    "pnpm", "postgres", "postgresql", "pro", "promo", "proto", "readme", "redis", "release", "roblox", "session",
    "slack", "sqlite", "supabase", "svg", "terminal", "tmux", "todo", "token",
    "twitter", "typescript", "ubuntu", "vercel", "vscode", "webhook",
    "windows", "workspace", "xcode", "youtube", "zed", "zsh",
    // 2文字の略語。単独では英語とみなさず、日本語と隣り合うときだけ使う
    "db", "ip", "pc", "tv", "vm",
];

/// 識別子で略語やほかの語と隣り合いやすい語 (baseURL, useAPI, database など)。
/// ローマ字としても読めるので、単独では英語とみなさない。
const IDENTIFIER_WORDS: &[&str] = &[
    "audio", "base", "case", "cookie", "device", "domain", "game", "gateway",
    "home", "line", "mode", "none", "note", "page", "remote", "route",
    "site", "size", "unique", "use", "video", "vision", "zone",
];

/// 末尾に数字が付くと英字の名前とみなす、ローマ字としても読める語。
const NUMBERED_WORDS: &[&str] = &["base", "sha", "vue"];

/// ローマ字としても読めるが、助詞が続けば英単語とみなせる語 ("apiwo")。
/// "date" (伊達) や "node" (ので) のように日本語とぶつかる語は入れない。
const READABLE_WORDS: &[&str] = &[
    "api", "audio", "button", "cache", "code", "cookie", "data", "device",
    "file", "image", "issue", "java", "linux", "module", "notion", "page", "queue",
    "release", "save", "session", "todo", "token", "value", "video",
];

/// 助詞が続けばファイル名とみなす拡張子 ("main.rsno")。
/// "go" や "c" "h" のようにローマ字の始まりになるものは、句点の後の日本語と区別できない。
const EXTENSIONS: &[&str] = &[
    "cpp", "css", "csv", "gif", "hpp", "html", "jpg", "js", "json", "jsonl", "jsx", "log",
    "luau", "md", "mp3", "mp4", "pdf", "png", "py", "qml", "rs", "sh", "sql", "svg", "toml", "ts",
    "tsv", "tsx", "txt", "xml", "yaml", "yml", "zip",
];

fn dictionary() -> &'static [&'static str] {
    static WORDS: OnceLock<Vec<&'static str>> = OnceLock::new();
    WORDS.get_or_init(|| DICTIONARY.lines().collect())
}

pub fn in_dictionary(word: &str) -> bool {
    dictionary().binary_search(&word).is_ok()
}

/// `prefix` で始まる単語が辞書にあるか。打ちかけの英単語を見分ける。
pub fn starts_dictionary_word(prefix: &str) -> bool {
    let words = dictionary();
    let at = words.partition_point(|w| *w < prefix);
    words.get(at).is_some_and(|w| w.starts_with(prefix))
}

/// 単独で英語とみなす語 (3文字以上)。
pub fn is_known(word: &str) -> bool {
    word.len() >= 3 && KNOWN.contains(&word)
}

/// ローマ字としても読める `word` を、後の `rest` から切り離してよい英単語とみなすか。
pub fn is_readable_word(word: &str, rest: &str) -> bool {
    // 「届く」「届かない」「届けて」は "todo" + k... と同じ綴りになる。
    let verb = word == "todo" && rest.starts_with('k') && !["kei", "kara"].iter().any(|s| rest.starts_with(s));
    READABLE_WORDS.contains(&word) && !verb
}

/// ファイル名 ("llam.cpp")。
pub fn is_file_name(word: &str) -> bool {
    word.rsplit_once('.').is_some_and(|(stem, extension)| {
        EXTENSIONS.contains(&extension)
            && stem.starts_with(|c: char| c.is_ascii_alphanumeric())
            && stem.ends_with(|c: char| c.is_ascii_alphanumeric())
            && stem.bytes().all(|b| b.is_ascii_alphanumeric() || b == b'-' || b == b'.')
    })
}

/// 英単語 + 番号 ("python3", "node18", "sha256")。
pub fn is_numbered(word: &str) -> bool {
    let name = word.trim_end_matches(|c: char| c.is_ascii_digit());
    name.len() < word.len() && (is_known(name) || NUMBERED_WORDS.contains(&name))
}

/// 手で選んだ語か、それをつなげた語 ("username", "database")。2文字の "os" "id" も含む。
pub fn is_name(word: &str) -> bool {
    if KNOWN.contains(&word) || IDENTIFIER_WORDS.contains(&word) || is_numbered(word) {
        return true;
    }
    (3..word.len().saturating_sub(2)).any(|i| {
        word.is_char_boundary(i)
            && (is_known(&word[..i]) || IDENTIFIER_WORDS.contains(&&word[..i]))
            && word.len() - i >= 3
            && is_name(&word[i..])
    })
}
