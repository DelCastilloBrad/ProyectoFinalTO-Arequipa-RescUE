#pragma once
#include "application/Repository.h"
namespace are {
class SqliteRepository final : public Repository {
  public:
    explicit SqliteRepository(QString path, bool demo = true);
    Snapshot load() const override;
    Result transact(const std::function<Result(Snapshot &)> &action) override;
    QString path() const {
        return filePath;
    }

  private:
    QString filePath;
};
} // namespace are
