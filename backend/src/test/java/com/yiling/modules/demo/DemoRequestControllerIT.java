package com.yiling.modules.demo;

import com.fasterxml.jackson.databind.ObjectMapper;
import org.junit.jupiter.api.Test;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.boot.test.autoconfigure.web.servlet.AutoConfigureMockMvc;
import org.springframework.boot.test.context.SpringBootTest;
import org.springframework.http.MediaType;
import org.springframework.jdbc.core.JdbcTemplate;
import org.springframework.security.test.context.support.WithAnonymousUser;
import org.springframework.security.test.context.support.WithMockUser;
import org.springframework.test.web.servlet.MockMvc;
import org.springframework.test.web.servlet.ResultActions;
import org.springframework.transaction.annotation.Transactional;

import java.util.HashMap;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.springframework.test.web.servlet.request.MockMvcRequestBuilders.post;
import static org.springframework.test.web.servlet.result.MockMvcResultMatchers.jsonPath;
import static org.springframework.test.web.servlet.result.MockMvcResultMatchers.status;

@SpringBootTest
@AutoConfigureMockMvc
@Transactional
class DemoRequestControllerIT {

    private static final String IP = "203.0.113.9"; // 文档专用地址段，不会与真实数据冲突

    @Autowired private MockMvc mockMvc;
    @Autowired private ObjectMapper objectMapper;
    @Autowired private JdbcTemplate jdbc;

    private ResultActions call(String url, Object body) throws Exception {
        return mockMvc.perform(post(url).header("X-Real-IP", IP)
                .contentType(MediaType.APPLICATION_JSON).content(objectMapper.writeValueAsString(body)));
    }

    private static Map<String, Object> form() {
        return new HashMap<>(Map.of("orgName", "测试单位IT", "contactName", "测试", "phone", "010-12345678", "content", "数据重复录入"));
    }

    private int rows() {
        return jdbc.queryForObject("SELECT COUNT(*) FROM site_demo_request WHERE client_ip = ?", Integer.class, IP);
    }

    @Test
    @WithAnonymousUser
    void visitorCanSubmit_withoutLogin_andLogHoldsNoPhone() throws Exception {
        Integer logs = jdbc.queryForObject("SELECT COUNT(*) FROM sys_oper_log", Integer.class);
        call("/site/demoRequest/submit", form()).andExpect(jsonPath("$.code").value(200));
        assertEquals(1, rows());
        assertEquals(logs, jdbc.queryForObject("SELECT COUNT(*) FROM sys_oper_log", Integer.class));
    }

    @Test
    @WithAnonymousUser
    void invalidInputIsRejected() throws Exception {
        Map<String, Object> noOrg = form();
        noOrg.put("orgName", "  ");
        call("/site/demoRequest/submit", noOrg).andExpect(jsonPath("$.message").value("请填写单位名称"));
        Map<String, Object> badPhone = form();
        badPhone.put("phone", "abc12345");
        call("/site/demoRequest/submit", badPhone).andExpect(jsonPath("$.code").value(400));
        Map<String, Object> tooLong = form();
        tooLong.put("content", "长".repeat(501));
        call("/site/demoRequest/submit", tooLong).andExpect(jsonPath("$.code").value(400));
        assertEquals(0, rows());
    }

    @Test
    @WithAnonymousUser
    void honeypotIsDroppedSilently() throws Exception {
        Map<String, Object> bot = form();
        bot.put("website", "http://spam.example");
        call("/site/demoRequest/submit", bot).andExpect(jsonPath("$.code").value(200));
        assertEquals(0, rows());
    }

    @Test
    @WithAnonymousUser
    void sameIpIsRateLimited() throws Exception {
        for (int i = 0; i < 10; i++) {
            call("/site/demoRequest/submit", form()).andExpect(jsonPath("$.code").value(200));
        }
        call("/site/demoRequest/submit", form()).andExpect(jsonPath("$.code").value(429));
        assertEquals(10, rows());
    }

    @Test
    @WithAnonymousUser
    void listRequiresLogin() throws Exception {
        call("/rest/demoRequest/listPage", Map.of()).andExpect(status().isUnauthorized());
    }

    @Test
    @WithMockUser(username = "it_plain_user")
    void listRequiresPermission() throws Exception {
        jdbc.update("INSERT INTO sys_user (username,nick_name,passwd,status) VALUES ('it_plain_user','x','x',1)");
        call("/rest/demoRequest/listPage", Map.of()).andExpect(jsonPath("$.code").value(403));
        call("/rest/demoRequest/delete", Map.of("ids", new long[]{1})).andExpect(jsonPath("$.code").value(403));
    }

    @Test
    @WithMockUser(username = "admin")
    void adminCanHandleAndDelete() throws Exception {
        call("/site/demoRequest/submit", form());
        Long id = jdbc.queryForObject("SELECT id FROM site_demo_request WHERE client_ip = ?", Long.class, IP);
        Map<String, Object> q = Map.of("keyword", "测试单位IT");
        call("/rest/demoRequest/listPage", q)
                .andExpect(jsonPath("$.data.total").value(1))
                .andExpect(jsonPath("$.data.records[0].handleStatus").value(0));
        call("/rest/demoRequest/update", Map.of("id", id, "handleStatus", 1, "remark", "已回电"))
                .andExpect(jsonPath("$.code").value(200));
        call("/rest/demoRequest/listPage", q).andExpect(jsonPath("$.data.records[0].remark").value("已回电"));
        call("/rest/demoRequest/delete", Map.of("ids", new long[]{id})).andExpect(jsonPath("$.code").value(200));
        call("/rest/demoRequest/listPage", q).andExpect(jsonPath("$.data.total").value(0));
    }
}
