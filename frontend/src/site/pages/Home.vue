<template>
  <section class="hero">
    <div class="wrap hero-grid">
      <div>
        <h1>一零物联<br />感知未来</h1>
        <p class="hero-text">为公安、政务和城市治理建设物联网与大数据平台。数据采集一次，多个系统都能用。</p>
        <div class="actions">
          <router-link to="/about#demo" class="btn btn-white">预约演示</router-link>
          <router-link to="/products" class="btn btn-line">查看产品方案</router-link>
        </div>
      </div>
      <figure>
        <img src="../assets/code-cyan.svg" alt="由横杠和圆环组成的六行图形" width="640" height="480" />
        <figcaption>横杠是 1，圆环是 0。六行编码，写的是 YILING。</figcaption>
      </figure>
    </div>
  </section>

  <section class="wrap section">
    <h2>从现场设备到指挥大屏，一套平台贯通</h2>
    <p class="lead">前端设备采集，中台统一治理，业务系统直接取用，指挥层看到同一份数据。</p>
    <div class="layers">
      <div v-for="l in layers" :key="l.key" class="layer" :class="`layer-${l.key}`">
        <h3>{{ l.name }}</h3>
        <p>{{ l.text }}</p>
      </div>
    </div>
  </section>

  <section class="band-grey">
    <div class="wrap section">
      <div class="split">
        <h2>三个方向，八个产品</h2>
        <router-link to="/products" class="more">全部产品方案</router-link>
      </div>
      <div class="directions">
        <div v-for="g in productGroups" :key="g.key" class="direction">
          <h3>{{ g.name }}</h3>
          <router-link v-for="p in g.items" :key="p.name" :to="`/products#${g.key}`">{{ p.name }}</router-link>
        </div>
      </div>
    </div>
  </section>

  <section class="band-deep">
    <div class="wrap section">
      <h2>十余年，做的是同一件事</h2>
      <div class="figures">
        <div v-for="f in figures" :key="f.text">
          <p class="figure-value"><span class="num">{{ f.value }}</span><span class="unit">{{ f.unit }}</span></p>
          <p class="figure-text">{{ f.text }}</p>
        </div>
      </div>
    </div>
  </section>

  <section class="wrap section split closing">
    <div>
      <h2>说说你们现在的系统和难处</h2>
      <p class="lead">留下联系方式，我们按你们的业务准备演示。</p>
    </div>
    <router-link to="/about#demo" class="btn btn-brand">预约演示</router-link>
  </section>
</template>

<script setup>
import { layers, productGroups, figures } from '../content'
</script>
