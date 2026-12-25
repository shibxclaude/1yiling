import { createRouter } from 'vue-router'
import Home from './pages/Home.vue'
import Products from './pages/Products.vue'
import About from './pages/About.vue'
import { pages } from './pages'

const components = { '/': Home, '/products': Products, '/about': About }

// history 由调用方传入：浏览器用 createWebHistory，预渲染用 createMemoryHistory
export function createSiteRouter(history) {
  return createRouter({
    history,
    routes: pages.map(({ path, title }) => ({ path, component: components[path], meta: { title } })),
    scrollBehavior(to, from, saved) {
      if (saved) return saved
      if (to.hash) {
        // vue-router 不读 CSS 的 scroll-margin，这里补上
        const el = document.getElementById(to.hash.slice(1))
        return el ? { el, top: parseFloat(getComputedStyle(el).scrollMarginTop) } : { top: 0 }
      }
      return { top: 0 }
    }
  })
}
