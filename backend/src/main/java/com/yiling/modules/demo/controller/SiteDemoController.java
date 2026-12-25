package com.yiling.modules.demo.controller;

import com.yiling.common.result.Result;
import com.yiling.modules.demo.dto.DemoSubmitDTO;
import com.yiling.modules.demo.service.DemoRequestService;
import jakarta.servlet.http.HttpServletRequest;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

/** 官网公开接口，无需登录（见 SecurityConfig）。 */
@RestController
@RequestMapping("site/demoRequest")
public class SiteDemoController {

    private final DemoRequestService service;

    public SiteDemoController(DemoRequestService service) {
        this.service = service;
    }

    // 方法名不用 save：LogAspect 会把 save 的参数写进操作日志，访客手机号不应进日志
    @PostMapping("submit")
    public Result<Void> submit(@RequestBody DemoSubmitDTO dto, HttpServletRequest request) {
        String ip = request.getHeader("X-Real-IP"); // 由 nginx 写入
        if (ip == null || ip.isBlank() || ip.length() > 64) {
            ip = request.getRemoteAddr();
        }
        service.submit(dto, ip);
        return Result.success();
    }
}
