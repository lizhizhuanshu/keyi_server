#include "common_cloud_computing_repository.h"

drogon::Task<CloudComputingPtr> CommonCloudComputingRepository::Find(uint32_t cloud_computing_id) {
  auto db = drogon::app().getFastDbClient();
  auto result = co_await db->execSqlCoro(
    "SELECT * FROM cloud_computing WHERE id = ?",
    cloud_computing_id
  );
  if (result.size() == 0) {
    co_return nullptr;
  }

  auto r = std::make_shared<CloudComputing>();
  r->id = result[0]["id"].as<uint32_t>();
  r->name = result[0]["name"].as<std::string>();
  r->remark = result[0]["remark"].as<std::string>();
  r->env = result[0]["env"].as<std::string>();
  r->code = result[0]["code"].as<std::string>();
  co_return r;
}


