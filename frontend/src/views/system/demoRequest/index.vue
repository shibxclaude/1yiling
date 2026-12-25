<template>
  <div class="app-container">
    <el-form v-show="showSearch" :model="query" inline @submit.prevent>
      <el-form-item label="关键字"><el-input v-model="query.keyword" placeholder="单位、联系人或电话" clearable @keyup.enter="search" /></el-form-item>
      <el-form-item label="状态">
        <el-select v-model="query.handleStatus" clearable style="width:120px"><el-option v-for="s in statuses" :key="s.value" :label="s.label" :value="s.value" /></el-select>
      </el-form-item>
      <el-form-item><el-button type="primary" @click="search">搜索</el-button><el-button @click="resetQuery">重置</el-button></el-form-item>
    </el-form>

    <el-row class="mb8">
      <el-button type="danger" :disabled="!selected.length" v-hasPermi="['system:demoRequest:remove']" @click="handleDelete(selected)">批量删除</el-button>
      <right-toolbar v-model:show-search="showSearch" @query-table="fetchList" />
    </el-row>

    <el-table v-loading="loading" :data="tableData" @selection-change="(v) => (selected = v.map((r) => r.id))">
      <el-table-column type="selection" width="45" />
      <el-table-column prop="orgName" label="单位名称" min-width="160" />
      <el-table-column prop="contactName" label="联系人" width="110" />
      <el-table-column prop="phone" label="联系电话" width="150" />
      <el-table-column prop="content" label="想解决的问题" min-width="200" show-overflow-tooltip />
      <el-table-column label="状态" width="90"><template #default="{ row }"><el-tag :type="statuses[row.handleStatus].type">{{ statuses[row.handleStatus].label }}</el-tag></template></el-table-column>
      <el-table-column prop="remark" label="跟进备注" min-width="140" show-overflow-tooltip />
      <el-table-column prop="createTime" label="提交时间" width="170" />
      <el-table-column label="操作" width="140" fixed="right">
        <template #default="{ row }">
          <el-button link type="primary" v-hasPermi="['system:demoRequest:edit']" @click="openDialog(row)">处理</el-button>
          <el-button link type="danger" v-hasPermi="['system:demoRequest:remove']" @click="handleDelete([row.id])">删除</el-button>
        </template>
      </el-table-column>
    </el-table>
    <pagination v-model:page="query.pageNo" v-model:limit="query.pageSize" :total="total" @pagination="fetchList" />

    <el-dialog v-model="dialogVisible" title="处理线索" width="560px">
      <el-descriptions :column="1" border class="mb8">
        <el-descriptions-item label="单位名称">{{ current.orgName }}</el-descriptions-item>
        <el-descriptions-item label="联系人">{{ current.contactName }}　{{ current.phone }}</el-descriptions-item>
        <el-descriptions-item label="想解决的问题"><span style="white-space:pre-wrap">{{ current.content || '未填写' }}</span></el-descriptions-item>
      </el-descriptions>
      <el-form :model="form" label-width="80px">
        <el-form-item label="状态"><el-radio-group v-model="form.handleStatus"><el-radio v-for="s in statuses" :key="s.value" :value="s.value">{{ s.label }}</el-radio></el-radio-group></el-form-item>
        <el-form-item label="跟进备注"><el-input v-model="form.remark" type="textarea" :rows="3" maxlength="500" show-word-limit /></el-form-item>
      </el-form>
      <template #footer><el-button @click="dialogVisible = false">取消</el-button><el-button type="primary" @click="submit">确定</el-button></template>
    </el-dialog>
  </div>
</template>

<script setup>
import { ref, reactive, onMounted } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import { listDemoRequestPage, updateDemoRequest, delDemoRequest } from '../../../api/system/demoRequest'
import Pagination from '../../../components/Pagination.vue'
import RightToolbar from '../../../components/RightToolbar.vue'

const statuses = [
  { value: 0, label: '待联系', type: 'warning' },
  { value: 1, label: '已联系', type: 'success' },
  { value: 2, label: '无效', type: 'info' }
]
const showSearch = ref(true)
const loading = ref(false)
const tableData = ref([])
const total = ref(0)
const selected = ref([])
const query = reactive({ keyword: '', handleStatus: null, pageNo: 1, pageSize: 10 })
const dialogVisible = ref(false)
const current = ref({})
const form = reactive({ id: null, handleStatus: 0, remark: '' })

async function fetchList() {
  loading.value = true
  try {
    const data = await listDemoRequestPage(query)
    tableData.value = data.records
    total.value = data.total
  } finally {
    loading.value = false
  }
}

function search() { query.pageNo = 1; fetchList() }
function resetQuery() { query.keyword = ''; query.handleStatus = null; search() }

function openDialog(row) {
  current.value = row
  Object.assign(form, { id: row.id, handleStatus: row.handleStatus, remark: row.remark || '' })
  dialogVisible.value = true
}

async function submit() {
  await updateDemoRequest(form)
  ElMessage.success('保存成功')
  dialogVisible.value = false
  fetchList()
}

function handleDelete(ids) {
  ElMessageBox.confirm(`确定删除 ${ids.length} 条线索吗？`, '提示', { type: 'warning' }).then(async () => {
    await delDemoRequest(ids)
    ElMessage.success('删除成功')
    fetchList()
  }).catch(() => {})
}

onMounted(fetchList)
</script>
