// 官网页面清单。main.js 用它区分官网和后台，预渲染用它生成 HTML 和站点地图。
// 新增页面：在这里加一行，并在 router.js 里登记组件。

export const origin = 'https://www.zky10.com' // 正式域名，用于 canonical 和站点地图

export const pages = [
  { path: '/', file: 'index.html', title: '一零科技｜物联网与大数据平台', description: '北京一零科技有限公司，为公安、政务和城市治理建设物联网与大数据平台。' },
  { path: '/products', file: 'products.html', title: '产品方案｜一零科技', description: '基层派出所多维数据融合平台、营商环境平台、中招综合管理平台等八个产品，面向公安、政务和教育考试。' },
  { path: '/about', file: 'about.html', title: '关于一零｜一零科技', description: '北京一零科技有限公司成立于 2015 年，从事物联网技术应用、平台架构设计和大数据分析。可在线预约产品演示。' }
]
