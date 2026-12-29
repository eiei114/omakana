mod words;

use std::collections::HashSet;
use std::slice;
use std::sync::OnceLock;

const ENTRIES: &[(&str, &str)] = &[
    ("kya", "きゃ"), ("kyu", "きゅ"), ("kyo", "きょ"),
    ("sha", "しゃ"), ("shu", "しゅ"), ("sho", "しょ"), ("shi", "し"),
    ("sya", "しゃ"), ("syu", "しゅ"), ("syo", "しょ"), ("she", "しぇ"),
    ("cha", "ちゃ"), ("chu", "ちゅ"), ("cho", "ちょ"), ("che", "ちぇ"), ("chi", "ち"),
    ("tya", "ちゃ"), ("tyu", "ちゅ"), ("tyo", "ちょ"),
    ("nya", "にゃ"), ("nyu", "にゅ"), ("nyo", "にょ"),
    ("hya", "ひゃ"), ("hyu", "ひゅ"), ("hyo", "ひょ"),
    ("mya", "みゃ"), ("myu", "みゅ"), ("myo", "みょ"),
    ("rya", "りゃ"), ("ryu", "りゅ"), ("ryo", "りょ"),
    ("gya", "ぎゃ"), ("gyu", "ぎゅ"), ("gyo", "ぎょ"),
    ("ja", "じゃ"), ("ju", "じゅ"), ("jo", "じょ"), ("je", "じぇ"),
    ("jya", "じゃ"), ("jyu", "じゅ"), ("jyo", "じょ"),
    ("zya", "じゃ"), ("zyu", "じゅ"), ("zyo", "じょ"), ("zye", "じぇ"),
    ("dya", "ぢゃ"), ("dyu", "ぢゅ"), ("dyo", "ぢょ"),
    ("bya", "びゃ"), ("byu", "びゅ"), ("byo", "びょ"),
    ("pya", "ぴゃ"), ("pyu", "ぴゅ"), ("pyo", "ぴょ"),
    ("tsa", "つぁ"), ("tsi", "つぃ"), ("tsu", "つ"), ("tse", "つぇ"), ("tso", "つぉ"),
    ("thi", "てぃ"), ("dhi", "でぃ"), ("fa", "ふぁ"), ("fi", "ふぃ"),
    ("fu", "ふ"), ("fe", "ふぇ"), ("fo", "ふぉ"), ("fyu", "ふゅ"),
    ("dhu", "でゅ"), ("twu", "とぅ"), ("dwu", "どぅ"), ("tye", "ちぇ"), ("jye", "じぇ"), ("va", "ゔぁ"), ("vi", "ゔぃ"),
    ("vu", "ゔ"), ("ve", "ゔぇ"), ("vo", "ゔぉ"),
    ("ka", "か"), ("ki", "き"), ("ku", "く"), ("ke", "け"), ("ko", "こ"),
    ("sa", "さ"), ("si", "し"), ("su", "す"), ("se", "せ"), ("so", "そ"),
    ("ta", "た"), ("ti", "ち"), ("tu", "つ"), ("te", "て"), ("to", "と"),
    ("na", "な"), ("ni", "に"), ("nu", "ぬ"), ("ne", "ね"), ("no", "の"),
    ("ha", "は"), ("hi", "ひ"), ("hu", "ふ"), ("he", "へ"), ("ho", "ほ"),
    ("ma", "ま"), ("mi", "み"), ("mu", "む"), ("me", "め"), ("mo", "も"),
    ("ya", "や"), ("yi", "い"), ("yu", "ゆ"), ("ye", "いぇ"), ("yo", "よ"),
    ("ra", "ら"), ("ri", "り"), ("ru", "る"), ("re", "れ"), ("ro", "ろ"),
    ("wa", "わ"), ("wi", "うぃ"), ("we", "うぇ"), ("wo", "を"),
    ("ga", "が"), ("gi", "ぎ"), ("gu", "ぐ"), ("ge", "げ"), ("go", "ご"),
    ("za", "ざ"), ("zi", "じ"), ("zu", "ず"), ("ze", "ぜ"), ("zo", "ぞ"),
    ("da", "だ"), ("di", "ぢ"), ("du", "づ"), ("de", "で"), ("do", "ど"),
    ("ba", "ば"), ("bi", "び"), ("bu", "ぶ"), ("be", "べ"), ("bo", "ぼ"),
    ("pa", "ぱ"), ("pi", "ぴ"), ("pu", "ぷ"), ("pe", "ぺ"), ("po", "ぽ"),
    ("ji", "じ"), ("ca", "か"), ("ci", "し"), ("cu", "く"), ("ce", "せ"),
    ("co", "こ"), ("la", "ら"), ("li", "り"), ("lu", "る"), ("le", "れ"),
    ("lo", "ろ"), ("xa", "ぁ"), ("xi", "ぃ"), ("xu", "ぅ"), ("xe", "ぇ"),
    ("xo", "ぉ"), ("xtu", "っ"), ("xtsu", "っ"), ("xya", "ゃ"), ("xyu", "ゅ"), ("xyo", "ょ"),
    ("a", "あ"), ("i", "い"), ("u", "う"), ("e", "え"), ("o", "お"),
    ("-", "ー"), (".", "。"), (",", "、"), ("?", "？"), ("!", "！"),
    ("(", "（"), (")", "）"),
];

fn is_vowel(c: char) -> bool {
    matches!(c, 'a' | 'i' | 'u' | 'e' | 'o')
}

fn is_consonant(c: char) -> bool {
    c.is_ascii_lowercase() && !is_vowel(c)
}

/// `first` で始まるローマ字を、長い順に返す。
fn entries_starting(first: u8) -> &'static [(&'static str, &'static str)] {
    type Table = Vec<Vec<(&'static str, &'static str)>>;
    static TABLE: OnceLock<Table> = OnceLock::new();
    let table = TABLE.get_or_init(|| {
        let mut table: Table = vec![Vec::new(); 128];
        for &(romaji, kana) in ENTRIES {
            table[romaji.as_bytes()[0] as usize].push((romaji, kana));
        }
        for entries in &mut table {
            entries.sort_by_key(|(romaji, _)| std::cmp::Reverse(romaji.len()));
        }
        table
    });
    table.get(first as usize).map_or(&[], Vec::as_slice)
}

fn is_prefix_of_entry(s: &str) -> bool {
    s.bytes()
        .next()
        .is_some_and(|first| entries_starting(first).iter().any(|(k, _)| k.starts_with(s)))
}

struct RomajiConverter {
    hiragana: String,
    pending: String,
}

impl RomajiConverter {
    fn new() -> Self {
        Self { hiragana: String::new(), pending: String::new() }
    }

    fn feed(&mut self, c: char) {
        self.pending.push(c.to_ascii_lowercase());
        self.process();
    }

    fn flush(&mut self) {
        if self.pending.is_empty() {
            return;
        }
        if self.pending == "n" || self.pending == "nn" {
            self.hiragana.push('ん');
        } else if self.pending == "tch" {
            self.hiragana.push('っ');
        } else {
            self.hiragana.push_str(&self.pending);
        }
        self.pending.clear();
    }

    fn display(&self) -> String {
        let mut out = self.hiragana.clone();
        out.push_str(&self.pending);
        out
    }

    /// 数字に挟まれた句読点・長音を半角の記号に戻す ("2。0" -> "2.0")。
    fn restore_number_separator(&mut self) {
        let mut tail = self.hiragana.chars().rev();
        let separator = match tail.next() {
            Some('。') => '.',
            Some('、') => ',',
            Some('ー') => '-',
            _ => return,
        };
        if tail.next().is_some_and(|c| c.is_ascii_digit()) {
            self.hiragana.pop();
            self.hiragana.push(separator);
        }
    }

    fn process(&mut self) {
        while !self.pending.is_empty() {
            let bytes = self.pending.as_bytes();
            if bytes.len() >= 2
                && bytes[0] == bytes[1]
                && is_consonant(bytes[0] as char)
                && bytes[0] != b'n'
            {
                if bytes.len() == 2 {
                    return;
                }
                self.hiragana.push('っ');
                self.pending.remove(0);
                continue;
            }

            if bytes[0] == b'n' {
                if bytes.len() == 1 {
                    return;
                }
                let next = bytes[1] as char;
                if next == '\'' {
                    self.hiragana.push('ん');
                    self.pending.drain(0..2);
                    continue;
                }
                // "nn" は、後に何が続いても「ん」("junni" -> じゅんい、"junnni" -> じゅんに)。
                if next == 'n' {
                    self.hiragana.push('ん');
                    self.pending.drain(0..2);
                    continue;
                }
                if next == 'y' {
                    if bytes.len() < 3 && is_prefix_of_entry(&self.pending) {
                        return;
                    }
                } else if !is_vowel(next) {
                    self.hiragana.push('ん');
                    self.pending.remove(0);
                    continue;
                }
            }

            let entry = entries_starting(bytes[0])
                .iter()
                .find(|(r, _)| self.pending.starts_with(r));
            if let Some((r, k)) = entry {
                self.hiragana.push_str(k);
                self.pending.drain(0..r.len());
                continue;
            }
            if is_prefix_of_entry(&self.pending) {
                return;
            }
            let c = self.pending.remove(0);
            if c.is_ascii_digit() {
                self.restore_number_separator();
            }
            self.hiragana.push(c);
        }
    }
}

fn converter_for(raw: &str) -> RomajiConverter {
    let mut c = RomajiConverter::new();
    for ch in raw.chars() {
        c.feed(ch);
    }
    c
}

fn has_ascii_letter(s: &str) -> bool {
    s.bytes().any(|b| b.is_ascii_alphabetic())
}

fn has_uppercase(s: &str) -> bool {
    s.bytes().any(|b| b.is_ascii_uppercase())
}

fn has_invalid_sokuon(s: &str) -> bool {
    let mut prev: Option<char> = None;
    for cp in s.chars() {
        if prev == Some('\u{3063}') {
            let n = cp as u32;
            let allowed = (0x304b..=0x3069).contains(&n)
                || (0x306f..=0x307d).contains(&n);
            if !allowed {
                return true;
            }
        }
        prev = Some(cp);
    }
    false
}

fn hira_to_kata_impl(s: &str) -> String {
    let mut out = String::with_capacity(s.len());
    for ch in s.chars() {
        let cp = ch as u32;
        if (0x3041..=0x3096).contains(&cp) {
            if let Some(k) = char::from_u32(cp + 0x60) {
                out.push(k);
                continue;
            }
        }
        out.push(ch);
    }
    out
}

fn only_ascii_letters(raw: &str) -> bool {
    !raw.is_empty() && raw.bytes().all(|b| b.is_ascii_alphabetic())
}

fn is_known_english(raw: &str) -> bool {
    let word = raw.trim_end_matches(|c: char| c.is_ascii_punctuation());
    words::is_known(&word.to_ascii_lowercase())
}

/// 記号で区切ったすべての語が英語か ("hello?", "api/data", "python3")。
fn is_english_text(raw: &str) -> bool {
    let mut tokens = raw
        .split(|c: char| !c.is_ascii_alphanumeric())
        .filter(|t| !t.is_empty())
        .peekable();
    tokens.peek().is_some()
        && tokens.all(|t| {
            let t = t.to_ascii_lowercase();
            words::is_known(&t) || words::is_numbered(&t)
        })
}

/// 最後まで打ち終えたローマ字として読めるか。
fn is_readable(raw: &str) -> bool {
    let mut c = converter_for(raw);
    c.flush();
    !has_ascii_letter(&c.hiragana) && !has_invalid_sokuon(&c.hiragana)
}

/// 日本語の文にはまず出ない、コード用の記号。
fn has_code_symbol(raw: &str) -> bool {
    raw.contains(['_', '\\', '`', '$', '{', '}', '|'])
}

/// 日本語のローマ字ではまず打たない綴りがあるか ("l" "v" "q" "x" と、"ch" 以外の "c")。
/// 英単語の切れ端を日本語と取り違えないために使う。
fn has_foreign_spelling(s: &str) -> bool {
    let b = s.as_bytes();
    (0..b.len()).any(|i| match b[i] {
        b'l' | b'v' | b'q' | b'x' => true,
        b'c' => !matches!(b.get(i + 1), None | Some(b'h' | b'c')),
        _ => false,
    })
}

fn trim_parens(s: &str) -> &str {
    s.trim_matches(['(', ')'])
}

/// 辞書にない英単語として区切ったか。日本語の打ち間違い ("eitanngno") かもしれない。
fn splits_unknown_word(raw: &str) -> bool {
    segments(raw, false).is_some_and(|s| {
        s.iter().any(|(latin, word)| {
            let word = word.to_ascii_lowercase();
            *latin && !words::is_name(&word) && !words::in_dictionary(&word)
        })
    }) && !has_uppercase(raw)
}

/// QWERTY で隣り合うキー。
fn neighbors(c: u8) -> &'static str {
    match c {
        b'a' => "qwsz", b'b' => "vghn", b'c' => "xdfv", b'd' => "serfcx",
        b'e' => "wsdr", b'f' => "drtgvc", b'g' => "ftyhbv", b'h' => "gyujnb",
        b'i' => "ujko", b'j' => "huikmn", b'k' => "jiolm", b'm' => "njk",
        b'n' => "bhjm", b'o' => "iklp", b'p' => "ol", b'r' => "edft",
        b's' => "awedxz", b't' => "rfgy", b'u' => "yhji", b'w' => "qase",
        b'y' => "tghu", b'z' => "asx", b'-' => "p",
        _ => "",
    }
}

/// 英単語で始まるか ("authenticationtoken")。
/// "pussyu" (プッシュ) のように、末尾の "y" が次の母音と拗音を作るときは英単語とみなさない。
fn starts_with_dictionary_word(s: &str) -> bool {
    (5..s.len()).any(|i| {
        let (word, next) = (&s[..i], s.as_bytes()[i] as char);
        words::in_dictionary(word) && !is_readable(word) && !(word.ends_with('y') && is_vowel(next))
    })
}

/// 1か所直せばローマ字として読める案を、直し方の自然な順に (直し方の点数, 案) で返す。
/// 英単語らしい入力では空。点数は小さいほど自然。
///
/// かなとして読める入力 ("koruiu") にも案を返す。直すかどうかは、読みが単語の並びに
/// なるかを辞書で調べられる呼び出し側が決める。
/// 長い入力では案が増えて重くなるので直さない。
fn typo_fixes(raw: &str) -> Vec<(u32, String)> {
    const MAX_LENGTH: usize = 100;
    const MAX_READABLE_LENGTH: usize = 60;
    const SPELLING: u32 = 1; // 仮名遣いの違い。src/omakana.cpp の kSpelling と同じ
    if raw.len() > MAX_LENGTH {
        return Vec::new();
    }
    // 知っている英単語で区切れたなら、打ち間違いではない ("konogitno")。
    if segments(raw, false).is_some() && !splits_unknown_word(raw) {
        return Vec::new();
    }
    let readable = is_readable(raw) && !has_uppercase(raw);
    if readable && raw.len() > MAX_READABLE_LENGTH {
        return Vec::new();
    }
    let letters = raw.trim_end_matches(['.', ',', '?', '!']);
    let lower = letters.to_ascii_lowercase();
    // 先頭の大文字の略語 ("IDEtekna") は直さない。
    let fixed = letters.bytes().take_while(|b| b.is_ascii_uppercase() || b.is_ascii_digit()).count();
    let body = &letters[fixed..];
    if !raw.is_ascii()
        || body.len() < 5
        || (fixed == 1)
        || body.contains(|c: char| !(c.is_ascii_lowercase() || c.is_ascii_digit() || c == '-'))
        || has_foreign_spelling(body)
        || !(readable
            || should_commit_latin_impl(raw)
            || is_mistyped_japanese(raw, false)
            || splits_unknown_word(raw))
        || is_english_text(raw)
        || words::is_name(&lower)
        || words::is_name(body)
        || (!readable && words::starts_dictionary_word(body))
        || starts_with_dictionary_word(body)
    {
        return Vec::new();
    }
    let mut out: Vec<(u32, String)> = Vec::new();
    let mut seen = HashSet::from([raw.to_string()]);
    let mut push = |cost: u32, s: String| {
        if !seen.insert(s.clone()) {
            return;
        }
        let body = s[fixed..].trim_end_matches(['.', ',', '?', '!']);
        let ok = !has_foreign_spelling(body)
            && is_readable(body)
            && (fixed == 0 || segments(&s, false).is_some());
        if ok {
            out.push((cost, s));
        }
    };
    let bytes = raw.as_bytes();
    let end = letters.len();
    let vowel = |i: usize| bytes.get(i).is_some_and(|&b| is_vowel(b as char));
    let replaced = |from: usize, to: usize, with: &str| format!("{}{with}{}", &raw[..from], &raw[to..]);
    if readable {
        // 「じ」と「ぢ」、「ず」と「づ」の取り違え ("tijimu" -> ちぢむ)
        for (wrong, right) in [("ji", "di"), ("zi", "di"), ("zu", "du"), ("di", "ji"), ("du", "zu")] {
            for (i, _) in letters.match_indices(wrong) {
                push(SPELLING, replaced(i, i + 2, right));
            }
        }
        for i in fixed..end {
            // 余分な "n" と、押しすぎた母音 ("so-sunno" -> "so-suno"、"teiiidesu" -> "teiidesu")
            if letters[i..].starts_with("nn") && vowel(i + 2) || vowel(i) && bytes[i] == raw.as_bytes()[i.max(1) - 1] && i > fixed {
                push(0, replaced(i, i + 1, ""));
            }
            // 長音の位置の間違い ("daunnrodo-" -> "daunnro-do")
            if bytes[i] == b'-' {
                for to in [i.saturating_sub(2), i.saturating_sub(3), i + 3, i + 4] {
                    if to > fixed && to <= end {
                        let mut s = replaced(i, i + 1, "");
                        s.insert(if to > i { to - 1 } else { to }, '-');
                        push(2, s);
                    }
                }
            }
            // 余分な「ん」
            if letters[i..].starts_with("nn") {
                push(3, replaced(i, i + 2, ""));
            }
            // 母音の間の子音の打ち漏らし ("hoii" -> "hosii")
            if i > fixed && vowel(i) && vowel(i - 1) {
                for c in "kstnhmyrwgzdbpj".chars() {
                    push(3, replaced(i, i, c.encode_utf8(&mut [0; 4])));
                }
            }
        }
    }
    // 母音の打ち漏らし
    for i in fixed + 1..=end {
        if is_consonant(bytes[i - 1] as char) && !(i < end && vowel(i)) {
            for v in ["a", "i", "u", "e", "o"] {
                push(0, replaced(i, i, v));
            }
        }
    }
    // 隣り合う2文字の入れ替わり
    for i in fixed..end.saturating_sub(1) {
        if bytes[i] != bytes[i + 1] {
            let swapped = [bytes[i + 1], bytes[i]];
            push(2, replaced(i, i + 2, std::str::from_utf8(&swapped).unwrap_or_default()));
        }
    }
    // 余分な1文字
    for i in fixed..end {
        push(3, replaced(i, i + 1, ""));
    }
    // 隣のキー
    for i in fixed..end {
        for c in neighbors(bytes[i]).chars() {
            push(4, replaced(i, i + 1, c.encode_utf8(&mut [0; 4])));
        }
    }
    out
}

/// 英字とローマ字が混ざった入力を (英字か, 区間) に分ける。混在でなければ None。
fn segments(raw: &str, preview: bool) -> Option<Vec<(bool, &str)>> {
    if !raw.is_ascii() || has_code_symbol(raw) {
        return None;
    }
    mixed_segments(raw, preview).or_else(|| word_segments(raw, preview))
}

/// 大文字の略語とローマ字が混ざった入力 ("IMEwotukau", "konoAPIha") を
/// (英字か, 区間) に分ける。混在入力でなければ None (全体を英語として扱う)。
///
/// - 略語は大文字2文字以上。末尾だけは1文字でもよい ("kotaehaA")。
///   大文字に続く数字も略語に含める ("MP3", "A4")。
/// - 略語の後のローマ字は子音で始まること。母音で始まるときは直前の大文字と
///   つながった単語 ("SQLite", "VSCode", "CMake") の可能性が高い。
/// - 先頭のローマ字は2かな以上。"iOS" や "eSIM" を守るため。
/// - どの区間も最後まで読めるローマ字で、英単語ではないこと。
///   `preview` のときは、末尾の打ちかけの子音を許す。
fn mixed_segments(raw: &str, preview: bool) -> Option<Vec<(bool, &str)>> {
    let bytes = raw.as_bytes();
    if !has_uppercase(raw) || !bytes.iter().any(|b| b.is_ascii_lowercase()) {
        return None;
    }
    let mut segments = Vec::new();
    let mut japanese = false;
    let mut start = 0;
    while start < bytes.len() {
        let latin = bytes[start].is_ascii_uppercase();
        let end = bytes[start..]
            .iter()
            .position(|b| {
                if latin {
                    !b.is_ascii_uppercase() && !b.is_ascii_digit()
                } else {
                    b.is_ascii_uppercase()
                }
            })
            .map_or(bytes.len(), |n| start + n);
        let segment = &raw[start..end];
        let last = end == bytes.len();
        let ok = if latin {
            segment.len() >= 2 || last
        } else if trim_parens(segment).is_empty() {
            true
        } else {
            japanese = true;
            is_romaji_segment(segment, start == 0, last && preview)
        };
        if !ok {
            return None;
        }
        segments.push((latin, segment));
        start = end;
    }
    japanese.then_some(segments)
}

/// 英単語の直後によく続く、助詞や「する」。
const FOLLOWERS: &[&str] = &[
    "wo", "ha", "ga", "no", "ni", "de", "to", "mo", "ya", "ka", "he", "na",
    "da", "tuka", "tsuka", "suru", "site", "sita", "sina", "tte", "nado", "toka",
];
const PARTICLE_ENDINGS: &[&str] = &["no", "wo", "ha", "ga", "ni", "de", "to", "mo", "na"];

fn starts_with_follower(rest: &str) -> bool {
    let rest = rest.trim_start_matches('(');
    FOLLOWERS.iter().any(|f| rest.starts_with(f))
}

/// 英単語に付く接尾語 (系、用、版、側、名、型、前、後、製、上、内、中、毎、向け、風) など。
/// 短く英単語の一部にもなりやすいので、知っている英単語の後でだけ使う。
const SUFFIXES: &[&str] = &[
    "kei", "you", "bann", "gawa", "mei", "gata", "mae", "go", "sei", "jou", "zyou", "nai",
    "chuu", "tyuu", "goto", "muke", "fuu", "huu", "risuto",
];

fn starts_with_suffix(rest: &str) -> bool {
    SUFFIXES.iter().any(|s| rest.starts_with(s))
}

/// 英単語の後に続く日本語として読めるか。短いものは助詞で始まるときだけ認める
/// ("macro" を "mac" + "ろ" にしないため)。
fn is_japanese_rest(rest: &str, preview: bool) -> bool {
    !has_uppercase(rest)
        && !has_foreign_spelling(rest)
        && is_romaji_segment(rest, false, preview)
        && (starts_with_follower(rest) || starts_with_suffix(rest) || converter_for(rest).hiragana.chars().count() >= 3)
}

/// 1語とみなす英単語の最大の長さ。長い入力で調べる範囲を抑える。
const MAX_WORD: usize = 32;

/// 英単語とローマ字が続いた入力 ("githubno", "konoslackde") を分ける。
///
/// - 全体がローマ字として読めるときは日本語を優先し、`words::is_readable_word`
///   の語に助詞が続くときだけ分ける。
/// - 全体が英単語かその打ちかけなら分けない ("include" を "inclu" + "で" にしない)。
/// - 英単語の前の日本語は、助詞で終わるときだけ認める。
fn word_segments(raw: &str, preview: bool) -> Option<Vec<(bool, &str)>> {
    let lower = raw.to_ascii_lowercase();
    if words::is_name(&lower) || words::in_dictionary(&lower) {
        return None;
    }
    let readable = !has_uppercase(raw) && is_readable(raw);
    let is_word = |word: &str| {
        words::is_name(word) || words::is_file_name(word) || (word.len() >= 4 && words::in_dictionary(word) && !is_readable(word))
    };

    for end in (2..raw.len().min(MAX_WORD + 1)).rev() {
        let (word, rest) = (&lower[..end], &raw[end..]);
        let accepted = if readable {
            // "n" で終わる語は、次の "n" や "y" と結びつく。
            // 「つぁ」「つぉ」は日本語にまず出ないので、"gitsousa" は "git" + "そうさ" と読む。
            let git = word == "git" && ["sa", "si", "se", "so"].iter().any(|s| rest.starts_with(s));
            (git || words::is_readable_word(word, rest))
                && (git || starts_with_follower(rest) || starts_with_suffix(rest))
                && !(word.ends_with('n') && rest.starts_with(['n', 'y']))
        } else {
            is_word(word) && (word.len() >= 3 || starts_with_follower(rest) || starts_with_suffix(rest))
        };
        if accepted && is_japanese_rest(rest, preview) {
            return Some(vec![(true, &raw[..end]), (false, rest)]);
        }
    }
    if readable {
        return None;
    }
    let mut prefix = converter_for(&raw[..raw.len().min(2)]);
    for start in 3..raw.len().saturating_sub(1) {
        let before = &raw[..start];
        // ここまでに読めない字があれば、この先も日本語としては読めない。
        prefix.feed(raw.as_bytes()[start - 1] as char);
        if has_ascii_letter(&prefix.hiragana) {
            break;
        }
        if has_uppercase(before)
            || !PARTICLE_ENDINGS.iter().any(|p| before.ends_with(p))
            || !is_romaji_segment(before, true, false)
        {
            continue;
        }
        for end in (start + 2..=raw.len().min(start + MAX_WORD)).rev() {
            let (word, rest) = (&lower[start..end], &raw[end..]);
            if is_word(word)
                && !is_readable(word)
                && (word.len() >= 4 || rest.is_empty() || starts_with_follower(rest) || starts_with_suffix(rest))
                && (rest.is_empty() || is_japanese_rest(rest, preview))
            {
                let mut out = vec![(false, before), (true, &raw[start..end])];
                if !rest.is_empty() {
                    out.push((false, rest));
                }
                return Some(out);
            }
        }
    }
    let end = unknown_word_end(raw, preview)?;
    // "konosveltno" の "kono" は英単語に含めない。
    let start = ["kono", "sono", "ano", "dono"]
        .iter()
        .find(|d| lower.starts_with(**d) && end >= d.len() + 3 && !is_readable(&lower[d.len()..end]))
        .map_or(0, |d| d.len());
    let mut out = vec![(true, &raw[start..end]), (false, &raw[end..])];
    if start > 0 {
        out.insert(0, (false, &raw[..start]));
    }
    Some(out)
}

/// 辞書にない英単語 ("robloxno") と助詞の境目。
///
/// 英単語が子音で終わり、その子音が次の助詞とつながって読めないときだけ認める。
/// 母音で終わる語は "inclu" + "で" のような切り方と区別できない。
fn unknown_word_end(raw: &str, preview: bool) -> Option<usize> {
    // 大文字の略語で始まるもの ("IDEtekna") は、略語の後の日本語の打ち間違い。
    let acronym = raw.bytes().take_while(u8::is_ascii_uppercase).count() >= 2;
    if acronym || is_mistyped_japanese(raw, preview) {
        return None;
    }
    let lower = raw.to_ascii_lowercase();
    (3..raw.len().saturating_sub(1).min(MAX_WORD + 1)).find(|&end| {
        let (word, rest) = (&lower[..end], &raw[end..]);
        let last = lower.as_bytes()[end - 1] as char;
        let next = rest.as_bytes()[0] as char;
        let joins = last == next
            || last == 'n'
            || next == 'y'
            || (next == 'h' && matches!(last, 's' | 'c' | 't' | 'd' | 'p' | 'g' | 'w' | 'k'));
        is_consonant(last)
            && !joins
            && word.bytes().all(|b| b.is_ascii_alphanumeric() || b == b'-')
            && converter_for(word).hiragana.chars().filter(|c| !c.is_ascii()).count() <= 4
            && starts_with_follower(rest)
            && is_japanese_rest(rest, preview)
    })
}

/// 1文字だけ打ち間違えた日本語らしい入力 ("...kasinaiktogaaru")。
/// 英語扱いにせず、読めた分をかなで見せて直せるようにする。
fn is_mistyped_japanese(raw: &str, preview: bool) -> bool {
    let letters = raw.trim_end_matches(['.', ',', '?', '!']);
    if letters.contains(|c: char| !(c.is_ascii_lowercase() || c.is_ascii_digit() || c == '-')) {
        return false;
    }
    if has_foreign_spelling(letters) || words::starts_dictionary_word(letters) || words::is_name(letters) {
        return false;
    }
    if starts_with_dictionary_word(letters) {
        return false;
    }
    let mut c = converter_for(raw);
    if !preview {
        c.flush();
    }
    let stray = c.hiragana.bytes().filter(u8::is_ascii_alphabetic).count();
    let kana = c.hiragana.chars().filter(|c| !c.is_ascii()).count();
    // 語尾だけが余るのは、英単語の複数形や過去形に多い。
    let stray_at_end = !preview && c.hiragana.ends_with(|c: char| c.is_ascii_alphabetic());
    stray == 1 && !stray_at_end && kana >= 6 && !has_invalid_sokuon(&c.hiragana)
}

fn is_romaji_segment(segment: &str, first: bool, unfinished: bool) -> bool {
    let body = trim_parens(segment);
    let Some(head) = body.chars().next() else {
        return false;
    };
    // かっこで区切られていれば、直前の大文字とつながった単語ではない。
    let detached = first || segment.starts_with(['(', ')']);
    if !(is_consonant(head) || (detached && is_vowel(head))) {
        return false;
    }
    let word = body.trim_end_matches(|c: char| c.is_ascii_punctuation());
    if words::is_name(word) {
        return false;
    }
    let mut c = converter_for(segment);
    if !unfinished {
        c.flush();
    }
    !has_ascii_letter(&c.hiragana)
        && !has_invalid_sokuon(&c.hiragana)
        && (!first || c.hiragana.chars().count() >= 2)
}

/// 混在入力の表示・かな変換。英字はそのまま、ローマ字だけをかなにする。
fn mixed_kana(raw: &str, preview: bool) -> Option<String> {
    let segments = segments(raw, preview)?;
    let count = segments.len();
    let mut out = String::new();
    for (i, (latin, segment)) in segments.into_iter().enumerate() {
        if latin {
            out.push_str(segment);
            continue;
        }
        let mut c = converter_for(segment);
        if preview && i + 1 == count {
            out.push_str(&c.display());
        } else {
            c.flush();
            out.push_str(&c.hiragana);
        }
    }
    Some(out)
}

fn should_commit_latin_impl(raw: &str) -> bool {
    if raw.is_empty() || segments(raw, false).is_some() {
        return false;
    }
    has_uppercase(raw)
        || has_code_symbol(raw)
        || is_english_text(raw)
        || (!is_readable(raw) && !is_mistyped_japanese(raw, false))
}

fn preview_latin_impl(raw: &str) -> bool {
    if raw.is_empty() || segments(raw, true).is_some() {
        return false;
    }
    if has_uppercase(raw) || has_code_symbol(raw) {
        return true;
    }
    let c = converter_for(raw);
    (has_ascii_letter(&c.hiragana) || has_invalid_sokuon(&c.hiragana))
        && !is_mistyped_japanese(raw, true)
}

unsafe fn input_bytes<'a>(ptr: *const u8, len: usize) -> &'a [u8] {
    if ptr.is_null() || len == 0 {
        &[]
    } else {
        slice::from_raw_parts(ptr, len)
    }
}

fn write_out(s: &str, out: *mut u8, cap: usize) -> i32 {
    let b = s.as_bytes();
    if b.len() > cap {
        return -1;
    }
    if !b.is_empty() {
        if out.is_null() {
            return -1;
        }
        unsafe {
            std::ptr::copy_nonoverlapping(b.as_ptr(), out, b.len());
        }
    }
    b.len() as i32
}

#[no_mangle]
pub extern "C" fn omakana_romaji_convert(
    raw: *const u8,
    raw_len: usize,
    out: *mut u8,
    out_cap: usize,
    flush: i32,
) -> i32 {
    let s = String::from_utf8_lossy(unsafe { input_bytes(raw, raw_len) });
    if flush != 0 {
        if let Some(mixed) = mixed_kana(&s, false) {
            return write_out(&mixed, out, out_cap);
        }
    }
    let mut c = converter_for(&s);
    if flush != 0 {
        c.flush();
    }
    write_out(&c.hiragana, out, out_cap)
}

#[no_mangle]
pub extern "C" fn omakana_romaji_display(
    raw: *const u8,
    raw_len: usize,
    out: *mut u8,
    out_cap: usize,
) -> i32 {
    let s = String::from_utf8_lossy(unsafe { input_bytes(raw, raw_len) });
    if let Some(mixed) = mixed_kana(&s, true) {
        return write_out(&mixed, out, out_cap);
    }
    let c = converter_for(&s);
    write_out(&c.display(), out, out_cap)
}

#[no_mangle]
pub extern "C" fn omakana_hira_to_kata(
    input: *const u8,
    input_len: usize,
    out: *mut u8,
    out_cap: usize,
) -> i32 {
    let s = String::from_utf8_lossy(unsafe { input_bytes(input, input_len) });
    write_out(&hira_to_kata_impl(&s), out, out_cap)
}

/// 打ち間違いを直した案。1行に「点数 TAB 案」。なければ 0。
#[no_mangle]
pub extern "C" fn omakana_typo_fixes(
    raw: *const u8,
    raw_len: usize,
    out: *mut u8,
    out_cap: usize,
) -> i32 {
    let s = String::from_utf8_lossy(unsafe { input_bytes(raw, raw_len) });
    let mut lines = String::new();
    for (cost, fix) in typo_fixes(&s) {
        lines.push_str(&format!("{cost}\t{fix}\n"));
    }
    write_out(&lines, out, out_cap)
}

#[no_mangle]
pub extern "C" fn omakana_preview_is_latin(raw: *const u8, raw_len: usize) -> i32 {
    let s = String::from_utf8_lossy(unsafe { input_bytes(raw, raw_len) });
    if preview_latin_impl(&s) { 1 } else { 0 }
}

#[no_mangle]
pub extern "C" fn omakana_should_commit_latin_on_space(
    raw: *const u8,
    raw_len: usize,
) -> i32 {
    let s = String::from_utf8_lossy(unsafe { input_bytes(raw, raw_len) });
    if should_commit_latin_impl(&s) { 1 } else { 0 }
}

#[no_mangle]
pub extern "C" fn omakana_should_default_latin(
    raw: *const u8,
    raw_len: usize,
    has_latin_context: i32,
) -> i32 {
    let s = String::from_utf8_lossy(unsafe { input_bytes(raw, raw_len) });
    if should_commit_latin_impl(&s) {
        return 1;
    }
    if segments(&s, false).is_some() || is_mistyped_japanese(&s, false) {
        return 0;
    }
    if only_ascii_letters(&s) && s.len() >= 2 && has_latin_context != 0 {
        return 1;
    }
    0
}

#[no_mangle]
pub extern "C" fn omakana_is_known_english(raw: *const u8, raw_len: usize) -> i32 {
    let s = String::from_utf8_lossy(unsafe { input_bytes(raw, raw_len) });
    if is_known_english(&s) { 1 } else { 0 }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn hira(raw: &str, flush: bool) -> String {
        let mut c = converter_for(raw);
        if flush { c.flush(); }
        c.hiragana
    }

    #[test]
    fn converts_romaji() {
        assert_eq!(hira("kyoutodehataraku", true), "きょうとではたらく");
        assert_eq!(hira("ishu-", true), "いしゅー");
        assert_eq!(hira("isyu-", true), "いしゅー");
        assert_eq!(hira("komitto", true), "こみっと");
        assert_eq!(hira("hello", true), "へっろ");
        assert_eq!(hira("chiisai", true), "ちいさい");
        assert_eq!(hira("macchi", true), "まっち");
        assert_eq!(hira("junni", true), "じゅんい");
        assert_eq!(hira("junnni", true), "じゅんに");
        assert_eq!(hira("juni", true), "じゅに");
        assert_eq!(hira("konnyaku", true), "こんやく");
        assert_eq!(hira("kinyoubi", true), "きにょうび");
        assert_eq!(hira("nihonnno", false), "にほんの");
        assert_eq!(hira("sinbunn", false), "しんぶん");
        assert_eq!(hira("fuyunofujisann", true), "ふゆのふじさん");
        assert!(!should_commit_latin_impl("konnnichiha"));
    }

    #[test]
    fn classifies_english() {
        assert!(should_commit_latin_impl("hello"));
        assert!(should_commit_latin_impl("Hello"));
        assert!(should_commit_latin_impl("issue"));
        assert!(!should_commit_latin_impl("ishu-"));
        assert!(!should_commit_latin_impl("hyoutodehataraku"));
        assert!(!should_commit_latin_impl("komitto"));
    }

    #[test]
    fn splits_mixed_input() {
        for (raw, want) in [
            ("IMEwotukatteiruninnsikidekiru?", "IMEをつかっているにんしきできる？"),
            ("konoIMEhabennri", "このIMEはべんり"),
            ("APItoIMEwotunagu", "APIとIMEをつなぐ"),
            ("honnAPIwoyobu.", "ほんAPIをよぶ。"),
            ("OKdesu", "OKです"),
            ("kotaehaA", "こたえはA"),
            ("MP3wokiku", "MP3をきく"),
            ("A4nokami", "A4のかみ"),
            ("konoRTX4090ha", "このRTX4090は"),
            ("asa7jiniAPIwo", "あさ7じにAPIを"),
        ] {
            assert_eq!(mixed_kana(raw, false).as_deref(), Some(want), "{raw}");
            assert!(!should_commit_latin_impl(raw), "{raw}");
            assert!(!preview_latin_impl(raw), "{raw}");
        }
    }

    #[test]
    fn keeps_mixed_case_words_latin() {
        for raw in [
            "Hello", "API", "GitHub", "iPhone", "TypeScript", "JavaScript", "YouTube",
            "SQLite", "VSCode", "CMake", "OAuth", "macOS", "iOS", "eSIM", "visionOS",
            "reCAPTCHA", "PDFs", "URLs", "GPUs", "APIkey", "JSONdata", "DBname", "DBnode",
            "baseURL", "useAPI", "imageURL", "tokenID", "userID", "PostgreSQL", "WebRTC",
            "LaTeX", "README.md", "NODE.js", "CI,CD", "OK?",
            "MP3", "B2B", "K8s", "GPT4o", "Python3",
        ] {
            assert!(should_commit_latin_impl(raw), "{raw}");
        }
    }

    #[test]
    fn splits_words_followed_by_japanese() {
        for (raw, want) in [
            ("githubno", "githubの"), ("GitHubno", "GitHubの"), ("apiwo", "apiを"),
            ("commitsuru", "commitする"), ("claudenikiku", "claudeにきく"),
            ("slackderennrakusuru", "slackでれんらくする"), ("usernamewo", "usernameを"),
            ("iPhonede", "iPhoneで"), ("VSCodewohiraku", "VSCodeをひらく"),
            ("osno", "osの"), ("prwomiru", "prをみる"), ("dataha", "dataは"),
            ("konogithubno", "このgithubの"), ("watasinogithub", "わたしのgithub"),
            ("python3de", "python3で"), ("robloxno", "robloxの"),
            ("robloxnohonnha", "robloxのほんは"), ("Robloxwotukau", "Robloxをつかう"),
            ("konopcnihaitteru", "このpcにはいってる"), ("konopc", "このpc"), ("pcwo", "pcを"),
            ("sonosveltno", "そのsveltの"), ("todokei", "todoけい"), ("todowotuika", "todoをついか"),
            ("todorisuto", "todoりすと"), ("slackyou", "slackよう"), ("iPhonebann", "iPhoneばん"),
            ("filemei", "fileめい"), ("pckei", "pcけい"), ("konopckei", "このpcけい"),
            ("roamni", "roamに"), ("pi-roamno", "pi-roamの"),
            ("gitsousanotabini", "gitそうさのたびに"), ("konogitnobubunndake", "このgitのぶぶんだけ"),
            ("sousanihookwokakete", "そうさにhookをかけて"), ("llam.cppno", "llam.cppの"),
            ("README.mdwohiraku", "README.mdをひらく"), ("foo.test.tsni", "foo.test.tsに"),
            ("pronohounimo", "proのほうにも"),
        ] {
            assert_eq!(mixed_kana(raw, false).as_deref(), Some(want), "{raw}");
            assert!(!should_commit_latin_impl(raw), "{raw}");
        }
        for raw in [
            "include", "macro", "intro", "apple", "readme", "username",
            "typescript", "website", "authentication",
            "authenticationtoken", "climate", "javascript", "src/main", "https://", "don't",
            "file_name", "eisuke@example.com", "hello?", "api/data",
            "llam.cpp", "README.md", "main.rs", "proto", "promo", "proxy",
        ] {
            assert!(should_commit_latin_impl(raw), "{raw}");
        }
        for raw in ["todoku", "todokanai", "todokete", "todoita", "todomaru", "todokoorinaku", "tuide", "dateni", "timeiteki", "imagennzai", "nodesuga", "mainiti", "chatto", "inside", "guide", "machine", "database", "gitsu", "sore.gohann", "sore.tosite"] {
            assert_eq!(mixed_kana(raw, false), None, "{raw}");
            assert!(!should_commit_latin_impl(raw), "{raw}");
        }
    }

    #[test]
    fn tolerates_one_typo() {
        let raw = "nihonngokasinaiktogaaru";
        assert!(!should_commit_latin_impl(raw));
        assert!(!preview_latin_impl(raw));
        assert_eq!(hira(raw, true), "にほんごかしないkとがある");
    }

    #[test]
    fn suggests_typo_fixes() {
        for (raw, want) in [
            ("susumetekudsai", "susumetekudasai"), ("nihonngokasinaiktogaaru", "nihonngokasinaikotogaaru"),
            ("IDEtekna", "IDEtekina"), ("kudsai.", "kudasai."), ("arigtaou", "arigatou"),
            ("yorosikku", "yorosiku"), ("wakarimasitw", "wakarimasite"),
            ("pussyusiteoiet", "pussyusiteoite"), ("koruiukoto", "kouiukoto"),
            ("tijimu", "tidimu"), ("hyoujisitehoii", "hyoujisitehosii"),
            ("daunnrodo-suu", "daunnro-dosuu"), ("so-sunno", "so-suno"),
        ] {
            let fixes = typo_fixes(raw);
            assert!(fixes.iter().any(|(_, f)| f == want), "{raw}: {fixes:?}");
        }
        for raw in ["authentication", "kubernetes", "github", "APIkey", "GitHub", "src/main", "config",
            "sousanihookwokakete", "konogitnobubunndake"] {
            assert!(typo_fixes(raw).is_empty(), "{raw}");
        }
    }

    #[test]
    fn converts_symbols() {
        for (raw, want) in [
            ("kana/kannji", "かな/かんじ"), ("10:30ni", "10:30に"), ("tukau(kari)", "つかう（かり）"),
            ("kinn'enn", "きん'えん"), ("kin'enn", "きんえん"),
        ] {
            assert_eq!(hira(raw, true), want);
        }
        for (raw, want) in [
            ("API(kari)wo", "API（かり）を"), ("tukau(API)", "つかう（API）"),
            ("github(kari)", "github（かり）"),
        ] {
            assert_eq!(mixed_kana(raw, false).as_deref(), Some(want), "{raw}");
        }
    }

    #[test]
    fn keeps_digits() {
        for (raw, want) in [
            ("asa7jiniokiru", "あさ7じにおきる"),
            ("sann3", "さん3"),
            ("dai3shou", "だい3しょう"),
            ("kaigiha15jikara", "かいぎは15じから"),
            ("yaku1,000enn.", "やく1,000えん。"),
            ("dai3.", "だい3。"),
            ("ba-jonn2.0", "ばーじょん2.0"),
        ] {
            assert_eq!(hira(raw, true), want);
            assert!(!should_commit_latin_impl(raw), "{raw}");
            assert!(!preview_latin_impl(raw), "{raw}");
        }
        for raw in ["python3", "node18", "sha256", "base64", "utf8", "mp3", "h264", "ipv6"] {
            assert!(should_commit_latin_impl(raw), "{raw}");
        }
    }

    #[test]
    fn previews_unfinished_mixed_input() {
        let steps = [
            ("IM", None), ("IME", None), ("IMEw", Some("IMEw")), ("IMEwo", Some("IMEを")),
            ("IMEwot", Some("IMEをt")), ("IMEwotu", Some("IMEをつ")),
        ];
        for (raw, want) in steps {
            assert_eq!(mixed_kana(raw, true).as_deref(), want, "{raw}");
        }
        // 打ちかけのまま確定するときは、入力したままの英字に戻す。
        assert!(should_commit_latin_impl("IMEw"));
    }
}
