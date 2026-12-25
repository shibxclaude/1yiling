<template>
  <section class="page-head">
    <div class="wrap">
      <h1>产品方案</h1>
      <p>面向公安、政务、教育考试三个方向，共八个产品。</p>
    </div>
  </section>
  <section class="wrap products">
    <div class="tabs" role="group" aria-label="按行业筛选">
      <button v-for="t in tabs" :key="t.key" type="button" :aria-pressed="current === t.key" @click="current = t.key">{{ t.name }}</button>
    </div>
    <div v-for="g in shown" :id="g.key" :key="g.key" class="group">
      <h2>{{ g.name }}</h2>
      <div class="cards">
        <article v-for="p in g.items" :key="p.name" class="card">
          <h3>{{ p.name }}</h3>
          <p>{{ p.text }}</p>
          <ul><li v-for="t in p.tags" :key="t">{{ t }}</li></ul>
        </article>
      </div>
    </div>
  </section>
</template>

<script setup>
import { computed, ref } from 'vue'
import { productGroups } from '../content'

const tabs = [{ key: 'all', name: '全部' }, ...productGroups]
const current = ref('all')
const shown = computed(() => productGroups.filter((g) => current.value === 'all' || g.key === current.value))
</script>
