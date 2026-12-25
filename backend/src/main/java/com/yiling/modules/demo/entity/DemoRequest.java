package com.yiling.modules.demo.entity;

import com.baomidou.mybatisplus.annotation.IdType;
import com.baomidou.mybatisplus.annotation.TableId;
import com.baomidou.mybatisplus.annotation.TableName;
import com.yiling.common.entity.BaseEntity;
import lombok.Data;
import lombok.EqualsAndHashCode;

/** 官网「预约演示」提交的线索。 */
@Data
@EqualsAndHashCode(callSuper = true)
@TableName("site_demo_request")
public class DemoRequest extends BaseEntity {
    @TableId(type = IdType.AUTO)
    private Long id;
    private String orgName;
    private String contactName;
    private String phone;
    private String content;
    private String clientIp;
    /** 0待联系 1已联系 2无效 */
    private Integer handleStatus;
    private String remark;
}
