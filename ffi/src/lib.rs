//! C ABI は各クレートの `#[no_mangle]` 関数。ここでは静的ライブラリに含めるために参照する。

pub use omakana_core as core;
pub use omakana_engine as engine;
