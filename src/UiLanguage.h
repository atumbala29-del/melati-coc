#pragma once

#include <QString>

class QApplication;
class QWidget;

namespace UiLanguage
{
enum class Language
{
    Indonesian,
    English
};

enum class Skin
{
    Classic,
    Modern
};

void initialize(const QString &applicationDirectory);
void install(QApplication *application);

Language current();
bool isEnglish();
bool setCurrent(Language language);

Skin skin();
bool isModernSkin();
bool setSkin(Skin skin);

QString translate(const QString &value);
void apply(QWidget *root);
}
