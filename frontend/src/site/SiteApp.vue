<template>
  <div class="site">
    <a class="skip" href="#main">跳到正文</a>
    <header class="header">
      <div class="wrap header-row">
        <router-link to="/" class="header-logo"><img src="./assets/logo-horizontal.svg" alt="一零科技 首页" width="135" height="36" /></router-link>
        <nav class="nav" aria-label="主导航">
          <router-link to="/">首页</router-link>
          <router-link to="/products">产品方案</router-link>
          <router-link to="/about">关于一零</router-link>
        </nav>
      </div>
    </header>
    <main id="main"><router-view /></main>
    <footer class="footer">
      <div class="wrap">
        <div class="footer-grid">
          <img src="./assets/logo-horizontal-white.svg" alt="一零科技" width="180" height="48" />
          <p><span v-for="a in company.addresses" :key="a" class="line">{{ a }}</span></p>
          <p><a class="line" :href="`mailto:${company.email}`">{{ company.email }}</a><span class="line">{{ company.site }}</span></p>
        </div>
        <p class="legal">
          <span>© {{ year }} {{ company.name }}</span>
          <a v-if="company.icp" href="https://beian.miit.gov.cn/" target="_blank" rel="noopener">{{ company.icp }}</a>
          <span v-if="company.policeRecord">{{ company.policeRecord }}</span>
        </p>
      </div>
    </footer>
  </div>
</template>

<script setup>
import { company } from './content'
const year = new Date().getFullYear()
</script>
