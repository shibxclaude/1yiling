package com.yiling.modules.demo.service;

import com.baomidou.mybatisplus.core.conditions.query.LambdaQueryWrapper;
import com.baomidou.mybatisplus.extension.plugins.pagination.Page;
import com.yiling.common.exception.BusinessException;
import com.yiling.common.result.PageResult;
import com.yiling.common.result.ResultCode;
import com.yiling.modules.demo.dto.DemoRequestDTO;
import com.yiling.modules.demo.dto.DemoSubmitDTO;
import com.yiling.modules.demo.entity.DemoRequest;
import com.yiling.modules.demo.mapper.DemoRequestMapper;
import org.springframework.stereotype.Service;

import java.time.LocalDateTime;
import java.util.List;
import java.util.regex.Pattern;

@Service
public class DemoRequestService {

    static final int MAX_PER_WINDOW = 10;
    static final int WINDOW_MINUTES = 10;
    private static final Pattern PHONE = Pattern.compile("^\\+?[0-9][0-9 \\-]{5,18}[0-9]$");

    private final DemoRequestMapper mapper;
    private final WecomNotifier notifier;

    public DemoRequestService(DemoRequestMapper mapper, WecomNotifier notifier) {
        this.mapper = mapper;
        this.notifier = notifier;
    }

    public void submit(DemoSubmitDTO dto, String clientIp) {
        if (dto.getWebsite() != null && !dto.getWebsite().isBlank()) {
            return; // 不告诉机器人它被识别了
        }
        DemoRequest e = new DemoRequest();
        e.setOrgName(text(dto.getOrgName(), "单位名称", 100, true));
        e.setContactName(text(dto.getContactName(), "联系人", 50, true));
        e.setPhone(text(dto.getPhone(), "联系电话", 30, true));
        e.setContent(text(dto.getContent(), "想解决的问题", 500, false));
        if (!PHONE.matcher(e.getPhone()).matches()) {
            throw badRequest("联系电话格式不正确");
        }

        // 已删除的也计入，否则后台一删就等于重置了限流
        Long recent = mapper.selectCount(new LambdaQueryWrapper<DemoRequest>()
                .eq(DemoRequest::getClientIp, clientIp)
                .ge(DemoRequest::getCreateTime, LocalDateTime.now().minusMinutes(WINDOW_MINUTES)));
        if (recent >= MAX_PER_WINDOW) {
            throw new BusinessException(429, "提交太频繁，请稍后再试");
        }

        e.setClientIp(clientIp);
        e.setHandleStatus(0);
        mapper.insert(e);
        notifier.demoRequested(e);
    }

    public PageResult<DemoRequest> listPage(DemoRequestDTO q) {
        LambdaQueryWrapper<DemoRequest> qw = new LambdaQueryWrapper<>();
        qw.ne(DemoRequest::getStatus, 0);
        qw.eq(q.getHandleStatus() != null, DemoRequest::getHandleStatus, q.getHandleStatus());
        if (q.getKeyword() != null && !q.getKeyword().isBlank()) {
            String k = q.getKeyword().trim();
            qw.and(w -> w.like(DemoRequest::getOrgName, k)
                    .or().like(DemoRequest::getContactName, k)
                    .or().like(DemoRequest::getPhone, k));
        }
        qw.orderByDesc(DemoRequest::getCreateTime).orderByDesc(DemoRequest::getId);
        return PageResult.of(mapper.selectPage(new Page<>(q.getPageNo(), q.getPageSize()), qw));
    }

    public void handle(DemoRequestDTO dto) {
        if (dto.getId() == null || dto.getHandleStatus() == null
                || dto.getHandleStatus() < 0 || dto.getHandleStatus() > 2) {
            throw badRequest("处理状态不正确");
        }
        DemoRequest e = new DemoRequest();
        e.setId(dto.getId());
        e.setHandleStatus(dto.getHandleStatus());
        e.setRemark(dto.getRemark() == null ? "" : dto.getRemark().trim());
        if (e.getRemark().length() > 500) {
            throw badRequest("跟进备注不能超过 500 字");
        }
        if (mapper.updateById(e) == 0) {
            throw new BusinessException("线索不存在");
        }
    }

    public void delete(List<Long> ids) {
        for (Long id : ids) {
            DemoRequest e = new DemoRequest();
            e.setId(id);
            e.setStatus(0);
            mapper.updateById(e);
        }
    }

    private static String text(String raw, String label, int max, boolean required) {
        String v = raw == null ? "" : raw.trim();
        if (v.isEmpty()) {
            if (required) throw badRequest("请填写" + label);
            return null;
        }
        if (v.length() > max) throw badRequest(label + "不能超过 " + max + " 字");
        return v;
    }

    private static BusinessException badRequest(String message) {
        return new BusinessException(ResultCode.PARAM_ERROR.getCode(), message);
    }
}
