<template>
  <section class="wrap section intro">
    <h1>让数据在一线<br />用得上</h1>
    <div>
      <p class="intro-lead">{{ company.name }}成立于 2015 年，总部位于北京市海淀区上地国际创业园。</p>
      <p class="intro-text">公司从事物联网技术应用、平台架构设计、大数据分析和云计算服务研发，业务覆盖警务平台、政务服务平台、智慧城市物联网平台、营商环境平台和数字化警务室建设。</p>
    </div>
  </section>

  <section class="band-grey">
    <div class="wrap section">
      <h2>五项能力</h2>
      <div class="abilities">
        <div v-for="a in abilities" :key="a.name"><h3>{{ a.name }}</h3><p>{{ a.text }}</p></div>
      </div>
    </div>
  </section>

  <section class="wrap section">
    <h2>发展历程</h2>
    <ol class="history">
      <li v-for="h in history" :key="h.year"><p class="num">{{ h.year }}</p><p>{{ h.text }}</p></li>
    </ol>
  </section>

  <section id="demo" class="band-brand">
    <div class="wrap section demo">
      <div>
        <h2>预约演示</h2>
        <p class="demo-text">留下单位和联系方式，写一两句现在遇到的问题。</p>
        <p class="demo-mail"><span>也可以直接来信</span><a :href="`mailto:${company.email}`">{{ company.email }}</a></p>
      </div>
      <demo-form />
    </div>
  </section>
</template>

<script setup>
import DemoForm from '../components/DemoForm.vue'
import { abilities, company, history } from '../content'
</script>
