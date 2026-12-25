import request from '../../utils/request'

export function listDemoRequestPage(query) { return request.post('/rest/demoRequest/listPage', query) }
export function updateDemoRequest(data) { return request.post('/rest/demoRequest/update', data) }
export function delDemoRequest(ids) { return request.post('/rest/demoRequest/delete', { ids: Array.isArray(ids) ? ids : [ids] }) }
