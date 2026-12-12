// Gerado por tools/legacyplus_art.py. Nao editar a mao.
// Pecas do atlas art/marcas/legacyplus-abertura.png (x, y, w, h em px).
// Glifos: ox/oy = canto da imagem em relacao a caneta na linha de base,
// adv = avanco; tudo em px de uma fonte de 160 px (LP_GLIFO_PX).
#ifndef NV_LEGACYPLUS_ATLAS_H
#define NV_LEGACYPLUS_ATLAS_H
#define LP_GLIFO_PX 160.0f
#define LP_MARCA_PX 640.0f
#define LP_ESPACO_ADV 46.50f
typedef struct { const char *nome; int x, y, w, h; float ox, oy, adv; } LpPeca;
static const LpPeca LP_PECAS[] = {
  { "TRI", 0, 0, 640, 640, 0.00f, 0.00f, 0.00f },
  { "ECO", 642, 0, 640, 640, 0.00f, 0.00f, 0.00f },
  { "BRILHO", 1284, 0, 256, 256, 0.00f, 0.00f, 0.00f },
  { "LINHA", 1542, 0, 256, 4, 0.00f, 0.00f, 0.00f },
  { "B_N", 1800, 0, 135, 118, -3.00f, -115.00f, 129.00f },
  { "B_U", 0, 642, 132, 121, -3.00f, -115.00f, 126.00f },
  { "B_V", 134, 642, 134, 118, -5.50f, -115.00f, 122.50f },
  { "B_I", 270, 642, 60, 118, -3.00f, -115.00f, 54.00f },
  { "B_O", 332, 642, 142, 123, -3.00f, -117.50f, 135.50f },
  { "B_L", 476, 642, 104, 118, -3.00f, -115.00f, 97.50f },
  { "B_E", 582, 642, 114, 118, -3.00f, -115.00f, 107.50f },
  { "B_G", 698, 642, 129, 123, -3.00f, -117.50f, 123.00f },
  { "B_A", 829, 642, 137, 118, -5.50f, -115.00f, 126.00f },
  { "B_C", 968, 642, 123, 123, -3.00f, -117.50f, 117.00f },
  { "B_Y", 1093, 642, 124, 118, -6.50f, -115.00f, 111.00f },
  { "B_MAIS", 1219, 642, 104, 101, -3.00f, -97.50f, 97.50f },
  { "R_L", 1325, 642, 100, 118, -3.00f, -115.00f, 94.00f },
  { "R_E", 1427, 642, 113, 118, -3.00f, -115.00f, 107.00f },
  { "R_G", 1542, 642, 130, 121, -3.00f, -116.50f, 123.50f },
  { "R_A", 1674, 642, 121, 118, -3.00f, -115.00f, 114.50f },
  { "R_C", 1797, 642, 120, 121, -3.00f, -116.50f, 113.50f },
  { "R_Y", 1919, 642, 108, 118, -3.00f, -115.00f, 101.50f },
};
#define LP_N_PECAS ((int)(sizeof LP_PECAS / sizeof *LP_PECAS))
#endif
