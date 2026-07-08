-- 迁移: 为 alarms 表添加 alarm_uuid 字段用于去重
-- 用途: 防止 MQTT QoS 1 消息重传导致告警重复插入
-- 执行: mysql -u root -p smartretail < migrate_alarms_add_uuid.sql

ALTER TABLE alarms
    ADD COLUMN alarm_uuid VARCHAR(128) DEFAULT NULL COMMENT '告警唯一标识(终端alarm_id+device_id)' AFTER description,
    ADD UNIQUE INDEX idx_alarm_uuid (alarm_uuid);

-- 为已存在数据填充默认值（不影响去重逻辑，仅处理历史数据）
UPDATE alarms SET alarm_uuid = CONCAT('legacy_', id) WHERE alarm_uuid IS NULL;

-- ============================================================
-- 存储过程: 定期清理超过30天的环境数据
-- ============================================================
DELIMITER //
DROP PROCEDURE IF EXISTS sp_cleanup_old_environment //
CREATE PROCEDURE sp_cleanup_old_environment(IN days_to_keep INT)
BEGIN
    IF days_to_keep IS NULL OR days_to_keep <= 0 THEN
        SET days_to_keep = 30;
    END IF;
    DELETE FROM environment WHERE created_at < DATE_SUB(NOW(), INTERVAL days_to_keep DAY);
    SELECT ROW_COUNT() AS deleted_rows;
END //
DELIMITER ;
