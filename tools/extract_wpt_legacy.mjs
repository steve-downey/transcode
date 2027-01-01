// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Run only when refreshing the reviewed WPT snapshot. No browser or network.
import {readFileSync} from "node:fs";
import {runInNewContext} from "node:vm";

const read = path => readFileSync("docs/wpt/" + path, "utf8");
const mistakes = read("textdecoder-mistakes.any.js");
function between(source, start, end) {
    const begin = source.indexOf(start);
    const finish = source.indexOf(end, begin + start.length);
    if (begin < 0 || finish < 0) throw Error("Missing WPT section " + start);
    return source.slice(begin + start.length, finish);
}

// Capture inputs to the browser assertions. Keep check's invalid flag even
// when both the successful and the failing decode produce U+FFFD.
const gb_ranges = [];
function check(bytes, text, invalid = false) {
    gb_ranges.push([bytes, text, invalid]);
}
runInNewContext(between(mistakes, "// Pointer ranges", "}, \`${encoding} version"),
    {check, checkAll: (...rows) => rows.forEach(row => check(...row))});
const gbk = read("legacy-mb-schinese/gbk/gbk-decoder.any.js");
const [pointers, points] = runInNewContext(
    gbk.slice(0, gbk.indexOf("for (let i")) + "\n[gbkPointers, codePoints]");
if (pointers.length !== points.length) throw Error("GBK index length mismatch");
const gbk_index = pointers.map((p, i) => {
    const t = p % 190;
    return [[Math.floor(p / 190) + 0x81, t + (t < 63 ? 64 : 65)],
            String.fromCodePoint(points[i]), null];
});

function vectors(marker, last = false) {
    const end = last ? mistakes.lastIndexOf(marker) : mistakes.indexOf(marker);
    const start = mistakes.lastIndexOf("const vectors =", end);
    if (end < 0 || start < 0) throw Error("Missing vectors for " + marker);
    return runInNewContext(mistakes.slice(start, end) + "\nvectors");
}
const replacement = vectors("vectors.gbk = vectors.gb18030");
const sticky = vectors("vectors.gbk = vectors.gb18030", true);
const jis0212 = vectors("for (const [bytes, expected] of vectors)");
const decode = {gb_ranges, gbk_index, jis0212};
for (const label of ["shift_jis", "big5", "euc-kr"]) {
    for (const [group, rows] of Object.entries({replacement, sticky})) {
        decode[label.replace("-", "_") + "_" + group] =
            rows[label].map(([bytes, text]) => [bytes, text, true]);
    }
}

// Run the href tests' own encoders before URL escaping. Null is the
// reference encoder's unmappable result. All three indexes are identical.
const jp = "legacy-mb-japanese/";
const jis = read(jp + "euc-jp/jis0208_index.js");
function href(dir, name, scalars) {
    const helper = read(jp + dir + "/" + name + "-encoder.js");
    const encoder = runInNewContext(jis + "\n" + helper + "\n" + name + "Encoder");
    return scalars.map(cp => [cp, encoder(String.fromCodePoint(cp))]);
}
const encode = {
    shift_jis: href("shift_jis", "sjis", [0x80, 0x2212]),
    euc_jp: href("euc-jp", "eucjp", [0x2212, 0x2d8]),
    iso_2022_jp: href("iso-2022-jp", "iso2022jp",
        [0x2212, ...Array.from({length: 63}, (_, i) => i + 0xff61)]),
};
const sjis = runInNewContext(jis + "\n" + read(jp + "shift_jis/sjis-decoder.js") + "\nsjisDecoder");
const iso = [];
const html = read("iso-2022-jp-encoder.html");
runInNewContext(
    html.slice(html.indexOf(' encode("s"'), html.lastIndexOf("</script>")),
    {encode: (...args) => iso.push(args)});
console.log(JSON.stringify({decode, encode, sjis80: sjis("80"), iso}, null, 2));
