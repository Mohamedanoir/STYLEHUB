#pragma once

#include "employe.h"

class QWidget;

bool ouvrirConnexionVisage(QWidget *parent, Employe *employe,
                           const Employe *inscription = nullptr);
