// 只在打包时由 scripts/prerender.mjs 调用
import { createSSRApp } from 'vue'
import { createMemoryHistory } from 'vue-router'
import { renderToString } from 'vue/server-renderer'
import SiteApp from './SiteApp.vue'
import { createSiteRouter } from './router'

export { origin, pages } from './pages'

export async function render(path) {
  const router = createSiteRouter(createMemoryHistory())
  router.push(path)
  await router.isReady()
  return renderToString(createSSRApp(SiteApp).use(router))
}
