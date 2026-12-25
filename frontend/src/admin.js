import { createApp } from 'vue'
import { createPinia } from 'pinia'
import ElementPlus from 'element-plus'
import 'element-plus/dist/index.css'
import * as ElementPlusIconsVue from '@element-plus/icons-vue'
import App from './App.vue'
import router from './router'
import hasPermi from './directive/hasPermi'
import './styles/index.scss'

const app = createApp(App)
for (const [key, component] of Object.entries(ElementPlusIconsVue)) {
  app.component(key, component)
}
app.directive('hasPermi', hasPermi)
app.use(createPinia())
app.use(ElementPlus)
app.use(router)
app.mount('#app')

document.title = 'yiling-manager 后台管理系统'
// index.html 为官网声明了移动端视口；后台是桌面布局，保持浏览器默认的 980 宽度
document.querySelector('meta[name="viewport"]')?.setAttribute('content', 'width=980')
