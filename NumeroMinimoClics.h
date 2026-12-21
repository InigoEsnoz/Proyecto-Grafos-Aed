#pragma once
#include "Grafo.h"
#include <vector>

std::vector<int> BFS_distancias(const Grafo& G, int s, int t = -1,
                                std::vector<int>* P = nullptr);
int BFS(const Grafo& G, int s, int t, std::vector<int>& P);
std::vector<int> recuperarCamino(const std::vector<int>& P, int t);
