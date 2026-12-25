package com.yiling.modules.demo.service;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.yiling.modules.demo.entity.DemoRequest;
import lombok.extern.slf4j.Slf4j;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.time.Duration;
import java.util.Map;
import java.util.concurrent.CompletableFuture;

/**
 * 有新预约时通知企业微信群机器人。
 * 异步发送，失败只记日志，不影响访客提交。日志里不能出现 webhook 地址，它带有密钥。
 */
@Slf4j
@Component
public class WecomNotifier {

    private static final int SUMMARY_LENGTH = 60;

    private final String webhook;
    private final ObjectMapper objectMapper;
    private final HttpClient http = HttpClient.newBuilder().connectTimeout(Duration.ofSeconds(5)).build();

    public WecomNotifier(@Value("${yiling.notify.wecom-webhook:}") String webhook, ObjectMapper objectMapper) {
        this.webhook = webhook.trim();
        this.objectMapper = objectMapper;
        log.info("企业微信预约提醒：{}", this.webhook.isEmpty() ? "未配置，不发送" : "已启用");
    }

    /** 返回是否发送成功，业务代码不需要等待它。 */
    public CompletableFuture<Boolean> demoRequested(DemoRequest e) {
        if (webhook.isEmpty()) {
            return CompletableFuture.completedFuture(false);
        }
        try {
            String body = objectMapper.writeValueAsString(
                    Map.of("msgtype", "text", "text", Map.of("content", message(e))));
            HttpRequest request = HttpRequest.newBuilder(URI.create(webhook))
                    .timeout(Duration.ofSeconds(10))
                    .header("Content-Type", "application/json; charset=utf-8")
                    .POST(HttpRequest.BodyPublishers.ofString(body))
                    .build();
            return http.sendAsync(request, HttpResponse.BodyHandlers.ofString())
                    .thenApply(this::accepted)
                    .exceptionally(t -> {
                        log.warn("企业微信预约提醒发送失败，线索 id={}，原因 {}", e.getId(), rootType(t));
                        return false;
                    });
        } catch (Exception ex) {
            log.warn("企业微信预约提醒发送失败，线索 id={}，原因 {}", e.getId(), rootType(ex));
            return CompletableFuture.completedFuture(false);
        }
    }

    /** 不含姓名和电话：群成员未必都有查看线索的权限。 */
    static String message(DemoRequest e) {
        StringBuilder sb = new StringBuilder("官网有新的演示预约\n单位：").append(oneLine(e.getOrgName()));
        if (e.getContent() != null) {
            String c = oneLine(e.getContent());
            sb.append("\n问题：").append(c.length() > SUMMARY_LENGTH ? c.substring(0, SUMMARY_LENGTH) + "…" : c);
        }
        return sb.append("\n联系方式请到后台「系统管理 - 预约线索」查看").toString();
    }

    /** 访客填写的换行会伪造出额外的消息行，压成一行。 */
    private static String oneLine(String s) {
        return s.replaceAll("\\s+", " ").trim();
    }

    // 企业微信出错时 HTTP 状态仍是 200，要看 errcode
    private boolean accepted(HttpResponse<String> response) {
        try {
            JsonNode code = objectMapper.readTree(response.body()).path("errcode");
            if (response.statusCode() == 200 && code.isInt() && code.asInt() == 0) {
                return true;
            }
            log.warn("企业微信拒收预约提醒，HTTP {}，errcode {}", response.statusCode(), code.asText("无"));
        } catch (Exception ex) {
            log.warn("企业微信返回内容无法识别，HTTP {}", response.statusCode());
        }
        return false;
    }

    private static String rootType(Throwable t) {
        while (t.getCause() != null) t = t.getCause();
        return t.getClass().getSimpleName();
    }
}
