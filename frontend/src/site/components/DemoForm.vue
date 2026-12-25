<template>
  <div v-if="done" ref="doneRef" class="form form-done" tabindex="-1">
    <h3>已收到你的预约</h3>
    <p>我们会按你留下的电话 {{ form.phone }} 联系你。</p>
    <button type="button" class="btn btn-outline" @click="reset">再提交一条</button>
  </div>
  <form v-else class="form" novalidate @submit.prevent="submit">
    <div v-for="f in fields" :key="f.key" class="field">
      <label :for="`demo-${f.key}`">{{ f.label }}<span v-if="!f.required" class="optional">（选填）</span></label>
      <component
        :is="f.rows ? 'textarea' : 'input'"
        :id="`demo-${f.key}`"
        :value="form[f.key]"
        :type="f.rows ? undefined : f.type"
        :rows="f.rows"
        :maxlength="f.max"
        :autocomplete="f.autocomplete"
        :required="f.required"
        :aria-invalid="errors[f.key] ? 'true' : undefined"
        :aria-describedby="errors[f.key] ? `demo-${f.key}-error` : undefined"
        @input="onInput(f.key, $event)"
      />
      <p v-if="errors[f.key]" :id="`demo-${f.key}-error`" class="error">{{ errors[f.key] }}</p>
    </div>
    <div class="trap" aria-hidden="true">
      <label for="demo-website">请勿填写</label>
      <input id="demo-website" v-model="form.website" type="text" tabindex="-1" autocomplete="off" />
    </div>
    <p v-if="failure" class="error" role="alert">{{ failure }}</p>
    <button type="submit" class="btn btn-brand" :disabled="sending">{{ sending ? '正在提交' : '提交预约' }}</button>
    <p class="privacy">以上信息仅用于与你联系和准备演示。</p>
  </form>
</template>

<script setup>
import { nextTick, reactive, ref } from 'vue'
import { company } from '../content'

const fields = [
  { key: 'orgName', label: '单位名称', type: 'text', autocomplete: 'organization', max: 100, required: true },
  { key: 'contactName', label: '联系人', type: 'text', autocomplete: 'name', max: 50, required: true },
  { key: 'phone', label: '联系电话', type: 'tel', autocomplete: 'tel', max: 20, required: true },
  { key: 'content', label: '想解决的问题', rows: 3, max: 500, required: false }
]
const PHONE = /^\+?[0-9][0-9 -]{5,18}[0-9]$/ // 与后端 DemoRequestService 保持一致

const empty = () => ({ orgName: '', contactName: '', phone: '', content: '', website: '' })
const form = reactive(empty())
const errors = reactive({})
const sending = ref(false)
const failure = ref('')
const done = ref(false)
const doneRef = ref()

// 动态的 <component :is="'input'"> 不支持 v-model，这里手动同步
function onInput(key, event) {
  form[key] = event.target.value
  errors[key] = ''
}

function validate() {
  for (const f of fields) errors[f.key] = f.required && !form[f.key].trim() ? `请填写${f.label}` : ''
  if (!errors.phone && !PHONE.test(form.phone.trim())) errors.phone = '请填写手机号，或带区号的座机号'
  return fields.find((f) => errors[f.key])
}

async function submit() {
  if (sending.value) return
  failure.value = ''
  const bad = validate()
  if (bad) {
    document.getElementById(`demo-${bad.key}`).focus()
    return
  }
  sending.value = true
  try {
    const res = await fetch('/api/site/demoRequest/submit', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(form),
      signal: AbortSignal.timeout(15000)
    })
    const body = await res.json()
    if (body.code === 200) {
      done.value = true
      await nextTick()
      doneRef.value.focus()
    } else if (body.code === 400 || body.code === 429) {
      failure.value = body.message
    } else {
      throw new Error(body.message)
    }
  } catch {
    failure.value = `没有提交成功，填写的内容还在。请稍后重试，或发邮件到 ${company.email}`
  } finally {
    sending.value = false
  }
}

function reset() {
  Object.assign(form, empty())
  done.value = false
}
</script>
