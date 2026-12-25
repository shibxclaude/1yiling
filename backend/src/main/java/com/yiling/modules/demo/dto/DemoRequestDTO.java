package com.yiling.modules.demo.dto;

import lombok.Data;

/** 后台查询与处理。 */
@Data
public class DemoRequestDTO {
    private Long id;
    private String keyword;
    private Integer handleStatus;
    private String remark;
    private Integer pageNo = 1;
    private Integer pageSize = 10;
}
