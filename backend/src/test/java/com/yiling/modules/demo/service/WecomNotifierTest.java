package com.yiling.modules.demo.service;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.sun.net.httpserver.HttpServer;
import com.yiling.modules.demo.entity.DemoRequest;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import java.net.InetSocketAddress;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;

import static org.junit.jupiter.api.Assertions.*;

class WecomNotifierTest {

    private final ObjectMapper json = new ObjectMapper();
    private final AtomicReference<String> received = new AtomicReference<>();
    private volatile String reply = "{\"errcode\":0,\"errmsg\":\"ok\"}";
    private HttpServer server;

    @BeforeEach
    void start() throws Exception {
        server = HttpServer.create(new InetSocketAddress("127.0.0.1", 0), 0);
        server.createContext("/", ex -> {
            received.set(new String(ex.getRequestBody().readAllBytes(), StandardCharsets.UTF_8));
            byte[] out = reply.getBytes(StandardCharsets.UTF_8);
            ex.sendResponseHeaders(200, out.length);
            ex.getResponseBody().write(out);
            ex.close();
        });
        server.start();
    }

    @AfterEach
    void stop() {
        server.stop(0);
    }

    private String url() {
        return "http://127.0.0.1:" + server.getAddress().getPort() + "/send?key=k";
    }

    private static DemoRequest lead(String content) {
        DemoRequest e = new DemoRequest();
        e.setId(1L);
        e.setOrgName("某某\n单位");
        e.setContactName("联系人甲");
        e.setPhone("010-12345678");
        e.setContent(content);
        return e;
    }

    private static boolean send(String url, DemoRequest e) throws Exception {
        return new WecomNotifier(url, new ObjectMapper()).demoRequested(e).get(15, TimeUnit.SECONDS);
    }

    @Test
    void sendsOrgAndSummary_withoutPersonalData() throws Exception {
        assertTrue(send(url(), lead("长".repeat(100))));
        JsonNode body = json.readTree(received.get());
        assertEquals("text", body.path("msgtype").asText());
        String text = body.path("text").path("content").asText();
        assertTrue(text.contains("单位：某某 单位\n"), text);
        assertTrue(text.contains("长".repeat(60) + "…"), text);
        assertFalse(text.contains("长".repeat(61)));
        assertFalse(received.get().contains("联系人甲"));
        assertFalse(received.get().contains("12345678"));
    }

    @Test
    void omitsSummaryLineWhenContentIsEmpty() throws Exception {
        assertTrue(send(url(), lead(null)));
        assertFalse(received.get().contains("问题："));
    }

    @Test
    void failuresNeverThrow() throws Exception {
        reply = "{\"errcode\":93000,\"errmsg\":\"invalid webhook url\"}";
        assertFalse(send(url(), lead("x")));
        reply = "<html>";
        assertFalse(send(url(), lead("x")));
        assertFalse(send("http://127.0.0.1:1/", lead("x")));
        assertFalse(send("not a url", lead("x")));
    }

    @Test
    void blankWebhookSendsNothing() throws Exception {
        assertFalse(send("  ", lead("x")));
        assertNull(received.get());
    }
}
