#include "project_repository.h"
#include <drogon/HttpAppFramework.h>
#include <string>

drogon::Task<ProjectPtr> ProjectRepository::FindProjectById(uint32_t id, uint32_t user_id) {
  auto db = drogon::app().getFastDbClient();
  auto result = co_await db->execSqlCoro(
    "SELECT * FROM project WHERE id = ? AND owner = ?", id, user_id);
  if (result.empty()) {
    co_return nullptr;
  }
  auto row = result.front();
  auto cloud_computing_id_ref = row["cloud_computing_id"];

  auto project = std::make_shared<Project>(
    id,
    row["name"].as<std::string>(),
    row["notice"].as<std::string>(),
    row["data"].as<std::string>(),
    cloud_computing_id_ref.isNull() ? 0 : cloud_computing_id_ref.as<uint32_t>(),
    row["account_init_mould_id"].isNull() ? 0 : row["account_init_mould_id"].as<uint32_t>());
  co_return project;
}