# Benchmark Corpora

Where the benchmark texts come from, and under what terms.
`uv run tools/download_benchmark_corpora.py` fetches them into
`data/benchmarks/` (gitignored) and writes `data/benchmarks/SOURCE.md` there,
with the retrieval date, each file's size, and its SHA-256. That generated file
is the record for a given download; this one describes the set.

## Corpus files

| Source | UTF-8 text | Derived encodings |
| ------ | ---------- | ----------------- |
| Wikipedia "Mars", English | `en_mars_utf8.txt` | |
| Wikipedia "Mars", Arabic | `ar_mars_utf8.txt` | |
| Wikipedia "Mars", Russian | `ru_mars_utf8.txt` | `ru_mars_windows1251.bin` |
| Wikipedia "Mars", Japanese | `ja_mars_utf8.txt` | `ja_mars_shiftjis.bin`, `ja_mars_eucjp.bin`, `ja_mars_iso2022jp.bin` |
| Wikipedia "Mars", Chinese (`zh-tw` variant) | `zh_mars_utf8.txt` | `zh_mars_gb18030.bin`, `zh_tw_mars_big5.bin` |
| Wikipedia "Mars", Korean | `ko_mars_utf8.txt` | `ko_mars_euckr.bin` |
| Project Gutenberg, *War and Peace* | `war_and_peace_utf8.txt` | `war_and_peace_utf16le.bin`, `war_and_peace_utf16be.bin` |
| Aozora Bunko, *Tale of Genji* 源氏物語 | `genji_monogatari_utf8.txt` | `genji_monogatari_shiftjis.bin`, `genji_monogatari_eucjp.bin` |
| Wikisource, *Journey to the West* 西遊記 | `xiyouji_utf8.txt` | `xiyouji_gb18030.bin`, `xiyouji_big5.bin` |

The derived files are produced from the UTF-8 text by Python's standard
codecs, with `errors="replace"`. Characters outside the target encoding are
replaced with `?` (0x3F).

The Chinese Mars article is fetched in its `zh-tw` variant so that its
Traditional characters convert to Big5.

## Sources and licenses

**Wikipedia, "Mars".** Retrieved through the MediaWiki API as a plain-text
extract:

```
https://{lang}.wikipedia.org/w/api.php?action=query&titles={title}&prop=extracts&explaintext=true&format=json
```

The Arabic, Japanese, Chinese and Korean articles are requested by their
native titles (المريخ, 火星, 火星, 화성), because "Mars" does not redirect there.
Content is under the Creative Commons Attribution-ShareAlike 4.0 International
License (CC BY-SA 4.0), <https://creativecommons.org/licenses/by-sa/4.0/>.
Attribution: Wikipedia contributors, "Mars", Wikipedia, The Free Encyclopedia.

```bibtex
@misc{wikipedia-mars-en,
  title        = {Mars},
  author       = {{Wikipedia contributors}},
  howpublished = {Wikipedia, The Free Encyclopedia},
  url          = {https://en.wikipedia.org/wiki/Mars},
  note         = {Retrieved via MediaWiki API, plain text extract},
  license      = {CC-BY-SA-4.0}
}
```

**Project Gutenberg, *War and Peace*** (ebook 2600),
<https://www.gutenberg.org/ebooks/2600>. Leo Tolstoy, translated by Louise and
Aylmer Maude. Public domain in the USA; see
<https://www.gutenberg.org/policy/license.html>.

**Aozora Bunko, *Tale of Genji*** (源氏物語), <https://www.aozora.gr.jp/>.
Murasaki Shikibu, in Yosano Akiko's modern Japanese version (1912–1913), all 56
chapters. Public domain in Japan.

**Chinese Wikisource, *Journey to the West*** (西遊記),
<https://zh.wikisource.org/wiki/西遊記>. Wu Cheng'en, 16th century, all 100
chapters. The text is public domain; Wikisource's content is under CC BY-SA 4.0.

## Checked-in samples

`benchmark/corpus/` holds a short excerpt of each Mars and *War and Peace*
file. A benchmark binary falls back to them when a file is missing from
`data/benchmarks/`; `make bench` downloads the full corpora first, so it
measures those.
