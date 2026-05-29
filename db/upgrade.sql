USE keyi_kami;

-- 添加extra_data字段（如果不存在）
ALTER TABLE account
ADD COLUMN IF NOT EXISTS extra_data VARCHAR(4096) DEFAULT NULL;
