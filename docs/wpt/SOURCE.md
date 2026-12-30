# Web Platform Tests — Encoding Test Vectors

Pristine upstream test data. **Do not edit.**

**Retrieved:** 2026-05-24

**Source:** Web Platform Tests (WPT) project, <https://github.com/web-platform-tests/wpt>

**License:** W3C 3-Clause BSD License

## File Provenance

| File | Source URL | SHA-256 |
| ---- | ---------- | ------- |
| `gb18030-decoder.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/legacy-mb-schinese/gb18030/gb18030-decoder.any.js | `c7871d3d6fcf91b5…` |
| `iso-2022-jp-decoder.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/iso-2022-jp-decoder.any.js | `e9d05ede7253463f…` |
| `single-byte-decoder.window.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/single-byte-decoder.window.js | `bf6bf81bd813f6f4…` |
| `textdecoder-utf16-surrogates.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/textdecoder-utf16-surrogates.any.js | `f04fabfe9a6fe3f2…` |
| `textdecoder-fatal.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/textdecoder-fatal.any.js | `083a058a10a2bdc7…` |
| `textdecoder-byte-order-marks.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/textdecoder-byte-order-marks.any.js | `dd73fab542fe5d7f…` |
| `textdecoder-fatal-single-byte.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/textdecoder-fatal-single-byte.any.js | `a4c8f7664ccf35a7…` |
| `textdecoder-eof.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/textdecoder-eof.any.js | `cf01fd20aa0dc4ea…` |
| `textdecoder-fatal-streaming.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/textdecoder-fatal-streaming.any.js | `f57d56e829f93ecf…` |
| `api-surrogates-utf8.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/api-surrogates-utf8.any.js | `66c441e9f6718f6e…` |
| `textencoder-utf16-surrogates.any.js` | https://raw.githubusercontent.com/web-platform-tests/wpt/master/encoding/textencoder-utf16-surrogates.any.js | `9f62d3946b773482…` |

## Full Checksums

- `gb18030-decoder.any.js`: `c7871d3d6fcf91b59519ae299ca620d912760f4d47d4656026f73d4a207ec11d`
- `iso-2022-jp-decoder.any.js`: `e9d05ede7253463f021107c2fd96f053739adb35011b61a59d5883b5238d0a31`
- `single-byte-decoder.window.js`: `bf6bf81bd813f6f42c3ef2c111d249aca18f48b3d040046aae156443ee7cb813`
- `textdecoder-utf16-surrogates.any.js`: `f04fabfe9a6fe3f24eb66e4967637cb73b6b874a33bd5214d27af1d38ed17f3f`
- `textdecoder-fatal.any.js`: `083a058a10a2bdc77e1da32d0acda791b568a6701c49db10cec2bfa1f7b9eab8`
- `textdecoder-byte-order-marks.any.js`: `dd73fab542fe5d7fea58b5ca7bffc916c3535dd0069bc537ae5f41d4c3996361`
- `textdecoder-fatal-single-byte.any.js`: `a4c8f7664ccf35a7192e813341f591216e46dad696d113252364df050038dd8e`
- `textdecoder-eof.any.js`: `cf01fd20aa0dc4ea6f450e276aeaed7e477bd58811bb2b0c97897e7ddb204ed1`
- `textdecoder-fatal-streaming.any.js`: `f57d56e829f93ecf33b96d0bb640e693b3ea54bb1baae1fcd3309867de58658b`
- `api-surrogates-utf8.any.js`: `66c441e9f6718f6e38c8bffeb52e25de785e8c4e1bc76d57b3cf1da98730b873`
- `textencoder-utf16-surrogates.any.js`: `9f62d3946b7734822ce9a1be906f9204718315df50c034f779afae894ae0753f`

## Legacy multibyte cases

These WPT encoding files were retrieved on 2026-12-30 under the same
W3C 3-Clause BSD license. Links below pin the exact revision. The three
Japanese encoder directories share a byte-identical jis0208 index. We
store one copy under euc-jp. The Shift_JIS character fixture is reduced
to its single selected span. Verify the full file hash below before
extracting the row from the downloaded file in binary mode.

```python
from pathlib import Path
import re

(row,) = re.findall(
    rb'<span data-cp="80" data-bytes="80">.*?</span>',
    Path("sjis_chars.html").read_bytes(),
)
Path("docs/wpt/legacy-mb-japanese/shift_jis/sjis_80.html").write_bytes(row + b"\n")
```

After reviewing changes to the pinned JavaScript, refresh the captured
reference results with Node.js. The normal Python and C++ tests use the
checked-in capture and need neither Node.js nor a browser. Run from the
repository root.

```sh
node tools/extract_wpt_legacy.mjs > tools/wpt_legacy.json
uv run tools/generate_wpt_vectors.py
```

Case IDs give the direction, group and zero-based position in source order.
The gb_ranges, replacement, sticky and jis0212 groups come from
textdecoder-mistakes.any.js. We use the whole-input results, omitting
browser session reset and chunk boundaries. The gbk_index group follows
gbk-decoder.any.js. The remaining decoder groups pair the HTML spans and
their assertions by position, except sjis_single which uses the selected
span and the WPT decoder. The encoder groups use each href helper for
the selected scalars in the extraction script. The iso_href group preserves
the literal URL expectations from iso-2022-jp-encoder.html in the capture.

| WPT source | SHA-256 of upstream file |
| --- | --- |
| [`iso-2022-jp-encoder.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/iso-2022-jp-encoder.html) | `904fc0bc930138c6490c7243591a01a1476376e890c923cfe58fe9004f6fbabf` |
| [`legacy-mb-japanese/euc-jp/eucjp-decode-errors.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/euc-jp/eucjp-decode-errors.html) | `880608fb3dc599aa07e0e4db2172b5ac288a6f4b0d88a914f2cd9f576e37b6c0` |
| [`legacy-mb-japanese/euc-jp/eucjp-encode-href-errors-misc.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/euc-jp/eucjp-encode-href-errors-misc.html) | `a54f27d83e646f81e338d3b6bbb08987c9e43be6b823cb2a55f4e0b1f9366cfa` |
| [`legacy-mb-japanese/euc-jp/eucjp-encode-href.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/euc-jp/eucjp-encode-href.html) | `3e2258efda8fa490d6a65f138b37b660e2855bbe8b82123a0672523ec58af28f` |
| [`legacy-mb-japanese/euc-jp/eucjp-encoder.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/euc-jp/eucjp-encoder.js) | `9e554c1474ac7f14020e0d69feb230b480dce512b0f5ab0fece3142f6f85c710` |
| [`legacy-mb-japanese/euc-jp/eucjp_errors.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/euc-jp/eucjp_errors.html) | `d952219e16fe6cc1f34d3b769340e61bba6ad9ccac3d4e274fad1557835ccce9` |
| [`legacy-mb-japanese/euc-jp/jis0208_index.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/euc-jp/jis0208_index.js) | `ed50c9cc0bdfad061b6974e989348b21349e790b6b910a5710f646f063032c36` |
| [`legacy-mb-japanese/iso-2022-jp/iso2022jp-encode-href.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/iso-2022-jp/iso2022jp-encode-href.html) | `b60ddda210bd64e4d82095e3126355cbe7e6f096790db3766816b92a39a1c74a` |
| [`legacy-mb-japanese/iso-2022-jp/iso2022jp-encoder.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/iso-2022-jp/iso2022jp-encoder.js) | `017d7055f3c2d5e9690c362feb2420899df2549893b851235ae1ae1b91f06d16` |
| [`legacy-mb-japanese/shift_jis/sjis-decode.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/shift_jis/sjis-decode.html) | `f16d0c617ad5d9b9d76993cccc1a9e6cb3c6f2b8e032bf33676fdccf86242e06` |
| [`legacy-mb-japanese/shift_jis/sjis-decoder.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/shift_jis/sjis-decoder.js) | `4e32a3c950a999fca2736c274fbfd7cb607f153aa8fa5418674e89f3ce7de502` |
| [`legacy-mb-japanese/shift_jis/sjis-encode-href.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/shift_jis/sjis-encode-href.html) | `253619fcc49b3ca7b73fccba45e589e211fe46c2e5fd12880772ce5ced8de1b8` |
| [`legacy-mb-japanese/shift_jis/sjis-encoder.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/shift_jis/sjis-encoder.js) | `7a67780f39a1538379d26c9b66ec45e3437f5c399ffb970aeb2a84fc36b849d1` |
| [`legacy-mb-japanese/shift_jis/sjis_chars.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-japanese/shift_jis/sjis_chars.html) | `1009e8b18f1191684494cf7e4d582cf8ba2680dd698c3f201822438cb94f76cd` |
| [`legacy-mb-korean/euc-kr/euckr-decode-errors.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-korean/euc-kr/euckr-decode-errors.html) | `11bbc1c1592d648a5a323b2ff22fe665231056f1e6de2faf017ae4c5c7f8adb5` |
| [`legacy-mb-korean/euc-kr/euckr_errors.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-korean/euc-kr/euckr_errors.html) | `bd3f3d69755753290ebf11bb5d89615e8a3d72ba012385ae8fad777d8b24e702` |
| [`legacy-mb-schinese/gbk/gbk-decoder.any.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-schinese/gbk/gbk-decoder.any.js) | `8ba750a62001e502135fdec8698e45744838bb1ff3008ac3e49f86fbcf8b4dbf` |
| [`legacy-mb-tchinese/big5/big5-decode-errors.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-tchinese/big5/big5-decode-errors.html) | `a85ac2e7a3cb95957e9af04c30ddc42f252804b182414090115284d5cb075475` |
| [`legacy-mb-tchinese/big5/big5_errors.html`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/legacy-mb-tchinese/big5/big5_errors.html) | `43510258c146da1be1c38d66ea9788ad19ed69b7b2f4f07f984fa5f71aa09ec4` |
| [`resources/decode-common.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/resources/decode-common.js) | `c70d7f477e9b04682fd517b3b6caa489816ed34fa88c1e6e7a0636e5a98a46f0` |
| [`resources/encode-href-common.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/resources/encode-href-common.js) | `d8a128a82b1b78c98c29271d52b69a761dfc04b37929799ecc510cdd8cd7a87f` |
| [`resources/ranges.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/resources/ranges.js) | `2c689c24b453fe9f286afc71ee3c71b3a96fda0890c2cc63f263802c00493c02` |
| [`textdecoder-mistakes.any.js`](https://raw.githubusercontent.com/web-platform-tests/wpt/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding/textdecoder-mistakes.any.js) | `c2b542da6d049fc7117c3813e4b11f080c3f9c9a9d48b0893ffe24c1ff33ed5d` |
