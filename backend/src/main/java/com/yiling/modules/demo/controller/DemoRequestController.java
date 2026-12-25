package com.yiling.modules.demo.controller;

import com.yiling.common.exception.BusinessException;
import com.yiling.common.result.PageResult;
import com.yiling.common.result.Result;
import com.yiling.common.result.ResultCode;
import com.yiling.modules.auth.service.AuthService;
import com.yiling.modules.auth.vo.UserInfoVO;
import com.yiling.modules.demo.dto.DemoRequestDTO;
import com.yiling.modules.demo.entity.DemoRequest;
import com.yiling.modules.demo.service.DemoRequestService;
import org.springframework.security.core.context.SecurityContextHolder;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

import java.util.List;
import java.util.Map;

/** 后台查看与处理预约线索。含访客联系方式，因此在服务端校验权限。 */
@RestController
@RequestMapping("rest/demoRequest")
public class DemoRequestController {

    private final DemoRequestService service;
    private final AuthService authService;

    public DemoRequestController(DemoRequestService service, AuthService authService) {
        this.service = service;
        this.authService = authService;
    }

    @PostMapping("listPage")
    public Result<PageResult<DemoRequest>> listPage(@RequestBody DemoRequestDTO query) {
        require("system:demoRequest:list");
        return Result.success(service.listPage(query));
    }

    @PostMapping("update")
    public Result<Void> update(@RequestBody DemoRequestDTO dto) {
        require("system:demoRequest:edit");
        service.handle(dto);
        return Result.success();
    }

    @PostMapping("delete")
    public Result<Void> delete(@RequestBody Map<String, List<Long>> body) {
        require("system:demoRequest:remove");
        service.delete(body.getOrDefault("ids", List.of()));
        return Result.success();
    }

    private void require(String perm) {
        UserInfoVO me = authService.getInfo(SecurityContextHolder.getContext().getAuthentication().getName());
        if (!me.getRoles().contains("admin") && !me.getPermissions().contains(perm)) {
            throw new BusinessException(ResultCode.FORBIDDEN.getCode(), ResultCode.FORBIDDEN.getMessage());
        }
    }
}
