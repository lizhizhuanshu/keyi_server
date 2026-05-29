#pragma once


#include "project.h"
#include <drogon/plugins/Plugin.h>
#include <drogon/utils/coroutine.h>

class ProjectRepository {
 public:
  ProjectRepository() = default;
  drogon::Task<ProjectPtr> FindProjectById(uint32_t id,uint32_t user_id);
};
