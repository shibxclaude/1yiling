// 官网和后台共用一个 index.html，但分开加载：访客不需要下载后台的组件库。
// 新增官网页面时，把路径加到 sitePaths。
import { sitePaths } from './site/paths'

const path = window.location.pathname.replace(/\/+$/, '') || '/'

if (sitePaths.includes(path)) import('./site/main')
else import('./admin')
