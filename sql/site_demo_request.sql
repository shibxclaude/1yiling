-- 官网「预约演示」线索表与后台菜单。
-- 全新部署：docker 初始化时会在 init.sql 之后自动执行。
-- 已有数据库：手动执行一次即可，可重复执行。
SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS site_demo_request (
  id            BIGINT AUTO_INCREMENT PRIMARY KEY,
  org_name      VARCHAR(100) NOT NULL COMMENT '单位名称',
  contact_name  VARCHAR(50)  NOT NULL COMMENT '联系人',
  phone         VARCHAR(30)  NOT NULL COMMENT '联系电话',
  content       VARCHAR(500) DEFAULT NULL COMMENT '想解决的问题',
  client_ip     VARCHAR(64)  DEFAULT NULL COMMENT '提交IP，用于限流',
  handle_status TINYINT      NOT NULL DEFAULT 0 COMMENT '0待联系 1已联系 2无效',
  remark        VARCHAR(500) DEFAULT NULL COMMENT '跟进备注',
  status        TINYINT      NOT NULL DEFAULT 1 COMMENT '0删除 1正常',
  create_user   VARCHAR(64)  DEFAULT NULL,
  create_time   DATETIME     DEFAULT NULL,
  update_user   VARCHAR(64)  DEFAULT NULL,
  update_time   DATETIME     DEFAULT NULL,
  KEY idx_ip_time (client_ip, create_time)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci COMMENT='官网预约演示线索表';

INSERT IGNORE INTO sys_menu (id,parent_id,menu_name,menu_type,menu_sort,icon,menu_path,menu_component,perms,status,create_user,create_time) VALUES
(1010,1,'预约线索','1',10,'phone','demoRequest','system/demoRequest/index','system:demoRequest:list',1,'system',NOW()),
(100092,1010,'线索处理','2',2,NULL,NULL,NULL,'system:demoRequest:edit',1,'system',NOW()),
(100093,1010,'线索删除','2',3,NULL,NULL,NULL,'system:demoRequest:remove',1,'system',NOW());

INSERT INTO sys_role_menu (role_id, menu_id)
SELECT 1, m.id FROM sys_menu m
WHERE m.id IN (1010,100092,100093)
  AND NOT EXISTS (SELECT 1 FROM sys_role_menu rm WHERE rm.role_id = 1 AND rm.menu_id = m.id);
