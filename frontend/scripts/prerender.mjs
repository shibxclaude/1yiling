// 在 vite build 之后运行：把官网页面渲染成完整 HTML，让搜索引擎不执行脚本也能读到内容。
//   dist/index.html、products.html、about.html  官网页面
//   dist/app.html                               后台用的空壳，nginx 对其余地址返回它
//   dist/sitemap.xml、robots.txt
import { readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs'
import { dirname, join } from 'node:path'
import { fileURLToPath, pathToFileURL } from 'node:url'
import { build } from 'vite'

const root = join(dirname(fileURLToPath(import.meta.url)), '..')
const dist = join(root, 'dist')
const temp = join(root, 'node_modules/.prerender')

function replaceOnce(html, from, to) {
  if (html.split(from).length !== 2) throw new Error(`index.html 里应当恰好有一处：${from}`)
  return html.replace(from, () => to)
}
const esc = (s) => s.replace(/&/g, '&amp;').replace(/"/g, '&quot;').replace(/</g, '&lt;')

try {
  await build({ root, logLevel: 'warn', build: { ssr: 'src/site/prerender.js', outDir: temp, emptyOutDir: true, copyPublicDir: false } })
  const { render, pages, origin } = await import(pathToFileURL(join(temp, 'prerender.js')))

  const shell = readFileSync(join(dist, 'index.html'), 'utf8')
  const home = pages.find((p) => p.path === '/')

  // 官网样式要写进 <head>，否则脚本加载前页面没有样式
  const css = readdirSync(join(dist, 'assets')).filter((f) => f.endsWith('.css') && readFileSync(join(dist, 'assets', f), 'utf8').includes('Yiling Sans'))
  if (css.length !== 1) throw new Error(`应当恰好有一个官网样式文件，实际 ${css.length} 个`)

  for (const p of pages) {
    const url = origin + p.path
    let html = replaceOnce(shell, `<title>${home.title}</title>`, `<title>${esc(p.title)}</title>`)
    html = replaceOnce(html, `content="${home.description}"`, `content="${esc(p.description)}"`)
    html = replaceOnce(html, '</head>', `  <link rel="canonical" href="${url}" />\n    <link rel="stylesheet" crossorigin href="/assets/${css[0]}">\n  </head>`)
    html = replaceOnce(html, '<div id="app"></div>', `<div id="app">${await render(p.path)}</div>`)
    writeFileSync(join(dist, p.file), html)
  }

  writeFileSync(join(dist, 'app.html'), replaceOnce(shell, '</head>', '  <meta name="robots" content="noindex" />\n  </head>'))
  writeFileSync(join(dist, 'sitemap.xml'), `<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n${pages.map((p) => `  <url><loc>${origin}${p.path}</loc></url>`).join('\n')}\n</urlset>\n`)
  writeFileSync(join(dist, 'robots.txt'), `User-agent: *\nDisallow: /api/\n\nSitemap: ${origin}/sitemap.xml\n`)
  console.log(`预渲染完成：${pages.map((p) => p.file).join('、')}`)
} finally {
  rmSync(temp, { recursive: true, force: true })
}
