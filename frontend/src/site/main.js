import { createApp } from 'vue'
import SiteApp from './SiteApp.vue'
import router from './router'
import './site.css'

createApp(SiteApp).use(router).mount('#app')
