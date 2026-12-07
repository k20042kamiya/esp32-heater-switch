// 状態を Preferences（フラッシュ）に保存する。書くのは中身が変わったときだけ。
#pragma once

#include <Preferences.h>

#include "Controller.h"

class StateStore {
 public:
  void begin();

  // 保存されていなければ false（初期状態のまま）
  bool load(PersistedState& out);

  // 前回保存した内容と違うときだけ書く（フラッシュの書き込み回数を抑える）
  void saveIfChanged(const PersistedState& s);

 private:
  Preferences prefs_;
  PersistedState saved_;
  bool hasSaved_ = false;
};
