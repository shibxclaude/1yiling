package com.yiling.modules.demo.dto;

import lombok.Data;

/** 访客提交的内容，只含表单字段。 */
@Data
public class DemoSubmitDTO {
    private String orgName;
    private String contactName;
    private String phone;
    private String content;
    /** 蜜罐字段：页面上不可见，填了的基本是机器人。 */
    private String website;
}
