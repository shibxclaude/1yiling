// 从 docs/fonts 裁剪官网用到的字，生成 src/site/assets/fonts/*.woff2。
// 改了官网文案后运行：npm run fonts
import { readFileSync, readdirSync, writeFileSync, mkdirSync } from 'node:fs'
import { join, dirname } from 'node:path'
import { fileURLToPath } from 'node:url'
import subsetFont from 'subset-font'

const root = join(dirname(fileURLToPath(import.meta.url)), '..')
const site = join(root, 'src/site')
const fonts = join(root, '../docs/fonts')
const out = join(site, 'assets/fonts')

const ascii = Array.from({ length: 95 }, (_, i) => String.fromCharCode(32 + i)).join('')
const text = readdirSync(site, { recursive: true })
  .filter((f) => /\.(vue|js)$/.test(f))
  .map((f) => readFileSync(join(site, f), 'utf8'))
  .join('')
const chars = [...new Set(ascii + text)].sort().join('')

mkdirSync(out, { recursive: true })
async function build(src, name, glyphs, options = {}) {
  const buf = await subsetFont(readFileSync(join(fonts, src)), glyphs, { targetFormat: 'woff2', ...options })
  writeFileSync(join(out, name), buf)
  console.log(name, `${(buf.length / 1024).toFixed(0)} KB`)
}
await build('NotoSansSC-VF.ttf', 'yiling-sans.woff2', chars, { variationAxes: { wght: { min: 400, max: 900 } } })
await build('BarlowCondensed-Bold.ttf', 'yiling-num.woff2', '0123456789')
