// 官网和后台共用一个 index.html，但分开加载：访客不需要下载后台的组件库。
// 新增官网页面时，在 site/pages.js 登记。
import { pages } from './site/pages'

const path = window.location.pathname.replace(/\/+$/, '') || '/'

if (pages.some((p) => p.path === path)) import('./site/main')
else import('./admin')
