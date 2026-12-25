package com.yiling.modules.demo.mapper;

import com.baomidou.mybatisplus.core.mapper.BaseMapper;
import com.yiling.modules.demo.entity.DemoRequest;
import org.apache.ibatis.annotations.Mapper;

@Mapper
public interface DemoRequestMapper extends BaseMapper<DemoRequest> {
}
