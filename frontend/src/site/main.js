import { createApp, createSSRApp } from 'vue'
import { createWebHistory } from 'vue-router'
import SiteApp from './SiteApp.vue'
import { createSiteRouter } from './router'
import './site.css'

const router = createSiteRouter(createWebHistory())
router.afterEach((to) => { document.title = to.meta.title })

// 正式环境的页面已预渲染，接管现有内容；开发环境是空壳，从头渲染
const prerendered = document.getElementById('app').hasChildNodes()
const app = (prerendered ? createSSRApp : createApp)(SiteApp).use(router)
router.isReady().then(() => app.mount('#app'))
