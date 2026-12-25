import { createRouter, createWebHistory } from 'vue-router'
import Home from './pages/Home.vue'
import Products from './pages/Products.vue'
import About from './pages/About.vue'

const router = createRouter({
  history: createWebHistory(),
  routes: [
    { path: '/', component: Home, meta: { title: '一零科技｜物联网与大数据平台' } },
    { path: '/products', component: Products, meta: { title: '产品方案｜一零科技' } },
    { path: '/about', component: About, meta: { title: '关于一零｜一零科技' } }
  ],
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

router.afterEach((to) => { document.title = to.meta.title })

export default router
