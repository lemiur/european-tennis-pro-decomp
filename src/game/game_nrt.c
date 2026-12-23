// game_nrt.c -- the narration: what the commentator says about a point, before a service and at the end
//
// Every phrase has a number, 0 to 367. The four game_nls_index tables give its recordings in Japanese, English, French and
// German: one for a man, one for a woman, where -1 means the same as for a man. The Japanese table is empty. The other tables
// give the phrases for an occasion.
//
// What a point was (point_type has the original's names): 0 an ace with spin, 1 a flat ace, 2 return ace, 3 smash, 4 volley,
// 5 flat, 6 topspin, 7 slice, 8 drop shot, 9 passing shot, 10 lob, 11 on the line, 12 into the net, 13 out, 14 and 15 a long
// rally that team 0 won or lost, 16 a sharp angle.
// Which of its phrases (pattern): 0 to 3 in turn, 4 and 5 when the last point was of the same kind, 6 after a charged shot,
// 7 at the end of a game, 8 to 11 by the winner's play style.
//
// Sound_RequestVagPlay(-30) waits 30 frames

#include "common.h"

static char *point_type[] = {
    "GAME_NRT_POINT_SERVE", "GAME_NRT_POINT_TOUCH", "GAME_NRT_POINT_RETURN", "GAME_NRT_POINT_SMASH",
    "GAME_NRT_POINT_VOLLEY", "GAME_NRT_POINT_FLAT", "GAME_NRT_POINT_SPIN", "GAME_NRT_POINT_SLICE",
    "GAME_NRT_POINT_DROP", "GAME_NRT_POINT_PASS", "GAME_NRT_POINT_LOB", "GAME_NRT_POINT_LINE",
    "GAME_NRT_POINT_NET", "GAME_NRT_POINT_OUT", "GAME_NRT_POINT_GET", "GAME_NRT_POINT_LOSE",
    "GAME_NRT_POINT_ANGLE"
};
static char *pattern[] = {
    "GAME_NRT_POINT_PATTERN_NORMAL1", "GAME_NRT_POINT_PATTERN_NORMAL2", "GAME_NRT_POINT_PATTERN_NORMAL3",
    "GAME_NRT_POINT_PATTERN_NORMAL4", "GAME_NRT_POINT_PATTERN_CONT1", "GAME_NRT_POINT_PATTERN_CONT2",
    "GAME_NRT_POINT_PATTERN_CHARGE", "GAME_NRT_POINT_PATTERN_GAME", "GAME_NRT_POINT_PATTERN_NETPLAYER",
    "GAME_NRT_POINT_PATTERN_ALLROUNDER", "GAME_NRT_POINT_PATTERN_HARDHITTER", "GAME_NRT_POINT_PATTERN_STROKER"
};

short game_nls_index_j[368][2] = { { 0 } };
short game_nls_index_e[368][2] = {
    { 333, -1 },
    { 334, -1 },
    { 335, -1 },
    { 336, -1 },
    { 337, -1 },
    { 342, -1 },
    { 342, -1 },
    { 343, -1 },
    { 421, -1 },
    { 424, -1 },
    { 430, 431 },
    { 432, -1 },
    { 436, 437 },
    { 438, 439 },
    { 440, -1 },
    { 442, -1 },
    { 318, -1 },
    { 319, 320 },
    { 321, -1 },
    { 322, -1 },
    { 325, -1 },
    { 326, -1 },
    { 328, -1 },
    { 330, -1 },
    { 374, 375 },
    { 376, -1 },
    { 382, 383 },
    { 384, -1 },
    { 388, 389 },
    { 391, -1 },
    { 392, -1 },
    { 393, -1 },
    { 445, -1 },
    { 446, 447 },
    { 450, 451 },
    { 452, 453 },
    { 456, 457 },
    { 458, -1 },
    { 459, 460 },
    { 461, 462 },
    { 463, 464 },
    { 467, 468 },
    { 472, 473 },
    { 474, 475 },
    { 100, -1 },
    { 101, -1 },
    { 102, -1 },
    { 103, -1 },
    { 107, 108 },
    { 109, 110 },
    { 111, -1 },
    { 117, 118 },
    { 123, 124 },
    { 125, -1 },
    { 128, -1 },
    { 135, 136 },
    { 396, -1 },
    { 399, -1 },
    { 400, -1 },
    { 401, -1 },
    { 402, -1 },
    { 403, 404 },
    { 405, -1 },
    { 407, -1 },
    { 408, -1 },
    { 411, 412 },
    { 417, 418 },
    { 419, 420 },
    { 344, -1 },
    { 347, -1 },
    { 348, -1 },
    { 349, -1 },
    { 353, -1 },
    { 355, -1 },
    { 357, -1 },
    { 363, 364 },
    { 365, -1 },
    { 368, -1 },
    { 370, -1 },
    { 371, -1 },
    { 44, -1 },
    { 45, -1 },
    { 50, -1 },
    { 51, -1 },
    { 53, 54 },
    { 55, -1 },
    { 57, -1 },
    { 58, -1 },
    { 64, 65 },
    { 66, -1 },
    { 67, 68 },
    { 69, 70 },
    { 280, -1 },
    { 281, 282 },
    { 283, -1 },
    { 284, 285 },
    { 286, -1 },
    { 287, -1 },
    { 290, -1 },
    { 291, 292 },
    { 212, -1 },
    { 213, 214 },
    { 215, -1 },
    { 220, 221 },
    { 222, -1 },
    { 223, -1 },
    { 224, -1 },
    { 225, -1 },
    { 176, -1 },
    { 177, -1 },
    { 178, -1 },
    { 181, -1 },
    { 182, -1 },
    { 185, 186 },
    { 187, -1 },
    { 250, 251 },
    { 252, 253 },
    { 254, -1 },
    { 255, -1 },
    { 258, 259 },
    { 262, 263 },
    { 266, 267 },
    { 268, -1 },
    { 269, 270 },
    { 271, 272 },
    { 273, -1 },
    { 274, -1 },
    { 277, -1 },
    { 278, 279 },
    { 293, 294 },
    { 298, 299 },
    { 300, -1 },
    { 301, -1 },
    { 302, 303 },
    { 304, 305 },
    { 306, -1 },
    { 307, 308 },
    { 309, 310 },
    { 311, 312 },
    { 315, -1 },
    { 317, -1 },
    { 188, 189 },
    { 190, -1 },
    { 191, 192 },
    { 193, 194 },
    { 195, 196 },
    { 197, -1 },
    { 200, 201 },
    { 206, 207 },
    { 208, -1 },
    { 209, -1 },
    { 210, -1 },
    { 211, -1 },
    { 1, -1 },
    { 2, -1 },
    { 7, -1 },
    { 22, 23 },
    { 26, 27 },
    { 30, 31 },
    { 34, 35 },
    { 38, 39 },
    { 42, 43 },
    { 137, -1 },
    { 140, -1 },
    { 143, -1 },
    { 144, -1 },
    { 147, -1 },
    { 148, -1 },
    { 149, -1 },
    { 150, -1 },
    { 151, -1 },
    { 152, -1 },
    { 155, -1 },
    { 156, -1 },
    { 157, -1 },
    { 158, -1 },
    { 159, -1 },
    { 160, -1 },
    { 165, -1 },
    { 166, -1 },
    { 167, 168 },
    { 169, -1 },
    { 170, -1 },
    { 171, -1 },
    { 172, -1 },
    { 71, -1 },
    { 74, 75 },
    { 76, -1 },
    { 77, 78 },
    { 79, 80 },
    { 83, -1 },
    { 86, -1 },
    { 87, -1 },
    { 89, -1 },
    { 90, -1 },
    { 94, 95 },
    { 96, -1 },
    { 97, -1 },
    { 476, -1 },
    { 479, -1 },
    { 480, -1 },
    { 484, 485 },
    { 486, -1 },
    { 490, 491 },
    { 494, 495 },
    { 496, 496 },
    { 497, 497 },
    { 498, 498 },
    { 499, 499 },
    { 500, 500 },
    { 501, 501 },
    { 502, 502 },
    { 503, 503 },
    { 504, 504 },
    { 505, 505 },
    { 506, 506 },
    { 507, 507 },
    { 508, 508 },
    { 509, 509 },
    { 510, 510 },
    { 511, 511 },
    { 512, 512 },
    { 513, 513 },
    { 514, 514 },
    { 515, 515 },
    { 516, 516 },
    { 517, 517 },
    { 518, 518 },
    { 519, 519 },
    { 520, 520 },
    { 521, 521 },
    { 522, 522 },
    { 523, 523 },
    { 524, 524 },
    { 525, 525 },
    { 526, 526 },
    { 527, 527 },
    { 528, 528 },
    { 529, 529 },
    { 530, 530 },
    { 531, 531 },
    { 532, 532 },
    { 533, 533 },
    { 534, 534 },
    { 535, 535 },
    { 536, 536 },
    { 537, 537 },
    { 538, 538 },
    { 539, 539 },
    { 540, 540 },
    { 541, 541 },
    { 542, 542 },
    { 543, 543 },
    { 544, 544 },
    { 545, 545 },
    { 546, 546 },
    { 547, 547 },
    { 548, 548 },
    { 549, 549 },
    { 550, 550 },
    { 551, 551 },
    { 552, 552 },
    { 553, 553 },
    { 554, 554 },
    { 555, 555 },
    { 556, 556 },
    { 557, 557 },
    { 558, 558 },
    { 559, 559 },
    { 560, 560 },
    { 561, 561 },
    { 562, 562 },
    { 563, 563 },
    { 564, 564 },
    { 565, 565 },
    { 566, 566 },
    { 567, 567 },
    { 568, 568 },
    { 569, 569 },
    { 570, 570 },
    { 571, 571 },
    { 572, 572 },
    { 573, 573 },
    { 574, 574 },
    { 575, 575 },
    { 576, 576 },
    { 577, 577 },
    { 578, 578 },
    { 579, 579 },
    { 580, 580 },
    { 581, 581 },
    { 582, 582 },
    { 583, 583 },
    { 584, 584 },
    { 585, 585 },
    { 586, 586 },
    { 587, 587 },
    { 588, 588 },
    { 589, 589 },
    { 590, 590 },
    { 591, 591 },
    { 592, 592 },
    { 593, 593 },
    { 594, 594 },
    { 595, 595 },
    { 596, 596 },
    { 597, 597 },
    { 598, 598 },
    { 599, 599 },
    { 600, 600 },
    { 601, 601 },
    { 602, 602 },
    { 603, 603 },
    { 604, 604 },
    { 605, 605 },
    { 606, 606 },
    { 607, 607 },
    { 608, 608 },
    { 609, 609 },
    { 610, 610 },
    { 611, 611 },
    { 612, 612 },
    { 613, 613 },
    { 614, 614 },
    { 615, 615 },
    { 616, 616 },
    { 617, 617 },
    { 618, 618 },
    { 619, 619 },
    { 620, 620 },
    { 621, 621 },
    { 622, 622 },
    { 623, 623 },
    { 624, 624 },
    { 625, 625 },
    { 626, 626 },
    { 627, 627 },
    { 628, 628 },
    { 629, 629 },
    { 630, 630 },
    { 631, 631 },
    { 632, 632 },
    { 633, 633 },
    { 634, 634 },
    { 635, 635 },
    { 636, 636 },
    { 637, 637 },
    { 638, 638 },
    { 639, 639 },
    { 640, 640 },
    { 641, 641 },
    { 642, 642 },
    { 643, 643 },
    { 644, 644 },
    { 645, 645 },
    { 646, 646 },
    { 647, 647 },
    { 648, 648 },
    { 649, 649 },
    { 650, 650 },
    { 651, 651 },
    { 652, 652 },
    { 653, 653 },
    { 654, 654 },
    { 655, 655 },
    { 656, 656 },
    { 657, 657 },
    { 658, -1 }
};
short game_nls_index_f[368][2] = {
    { 333, -1 },
    { 334, -1 },
    { 335, -1 },
    { 336, -1 },
    { 337, -1 },
    { 342, -1 },
    { 342, -1 },
    { 343, -1 },
    { 421, -1 },
    { 424, -1 },
    { 430, 431 },
    { 433, -1 },
    { 436, 437 },
    { 438, 439 },
    { 441, -1 },
    { 442, -1 },
    { 318, -1 },
    { 319, 320 },
    { 321, -1 },
    { 322, -1 },
    { 325, -1 },
    { 326, -1 },
    { 328, -1 },
    { 330, -1 },
    { 374, 375 },
    { 376, -1 },
    { 382, 383 },
    { 384, -1 },
    { 385, -1 },
    { 390, -1 },
    { 392, -1 },
    { 393, -1 },
    { 443, -1 },
    { 448, 449 },
    { 450, 451 },
    { 452, 453 },
    { 454, 455 },
    { 458, -1 },
    { 459, 460 },
    { 461, 462 },
    { 463, 464 },
    { 467, 468 },
    { 469, -1 },
    { 474, 475 },
    { 100, -1 },
    { 101, -1 },
    { 102, -1 },
    { 104, -1 },
    { 106, -1 },
    { 109, 110 },
    { 113, -1 },
    { 117, 118 },
    { 121, 122 },
    { 125, -1 },
    { -1, -1 },
    { -1, -1 },
    { 396, -1 },
    { 399, -1 },
    { 400, -1 },
    { 401, -1 },
    { 402, -1 },
    { 403, 404 },
    { 406, -1 },
    { 407, -1 },
    { 408, -1 },
    { 411, 412 },
    { 413, -1 },
    { -1, -1 },
    { 344, -1 },
    { 347, -1 },
    { 348, -1 },
    { 349, -1 },
    { 354, -1 },
    { 356, -1 },
    { 357, -1 },
    { -1, -1 },
    { 367, -1 },
    { 369, -1 },
    { 370, -1 },
    { 371, -1 },
    { 44, -1 },
    { 45, -1 },
    { 50, -1 },
    { 51, -1 },
    { 52, -1 },
    { 56, -1 },
    { 57, -1 },
    { 58, -1 },
    { 64, 65 },
    { 66, -1 },
    { 67, 68 },
    { 69, 70 },
    { 280, -1 },
    { 281, 282 },
    { 283, -1 },
    { 284, 285 },
    { 286, -1 },
    { 287, -1 },
    { 290, -1 },
    { 291, 292 },
    { 212, -1 },
    { 213, 214 },
    { 216, 217 },
    { 220, 221 },
    { 222, -1 },
    { 223, -1 },
    { 224, -1 },
    { 225, -1 },
    { 176, -1 },
    { 177, -1 },
    { 178, -1 },
    { 179, -1 },
    { 182, -1 },
    { 185, 186 },
    { 187, -1 },
    { 250, 251 },
    { 252, 253 },
    { 254, -1 },
    { 255, -1 },
    { 258, 259 },
    { 264, 265 },
    { 266, 267 },
    { 268, -1 },
    { 269, 270 },
    { 271, 272 },
    { 273, -1 },
    { 274, -1 },
    { 277, -1 },
    { 278, 279 },
    { 293, 294 },
    { 298, 299 },
    { 300, -1 },
    { 301, -1 },
    { 302, 303 },
    { 304, 305 },
    { 306, -1 },
    { 307, 308 },
    { 309, 310 },
    { 311, 312 },
    { 313, -1 },
    { 317, -1 },
    { 226, 227 },
    { 228, -1 },
    { 231, 232 },
    { 233, 234 },
    { 235, 236 },
    { 237, -1 },
    { 238, 239 },
    { 240, 241 },
    { 242, -1 },
    { 243, -1 },
    { 244, -1 },
    { 247, -1 },
    { 1, -1 },
    { 4, -1 },
    { 5, -1 },
    { 22, 21 },
    { 26, 27 },
    { 30, 31 },
    { 34, 35 },
    { 38, 39 },
    { 42, 43 },
    { 137, -1 },
    { 140, -1 },
    { 143, -1 },
    { 144, -1 },
    { 147, -1 },
    { 148, -1 },
    { 149, -1 },
    { 150, -1 },
    { 151, -1 },
    { 152, -1 },
    { 155, -1 },
    { 156, -1 },
    { 157, -1 },
    { 158, -1 },
    { 159, -1 },
    { 160, -1 },
    { 165, -1 },
    { 166, -1 },
    { 167, 168 },
    { 169, -1 },
    { 170, -1 },
    { 171, -1 },
    { 173, -1 },
    { 72, -1 },
    { -1, -1 },
    { 76, -1 },
    { 77, 78 },
    { 79, 80 },
    { 83, -1 },
    { 86, -1 },
    { 87, -1 },
    { 89, -1 },
    { 90, -1 },
    { 93, -1 },
    { 96, -1 },
    { 98, 99 },
    { 477, 478 },
    { 479, -1 },
    { 480, -1 },
    { 484, 485 },
    { 486, -1 },
    { 490, 491 },
    { 494, 495 },
    { 496, 496 },
    { 497, 497 },
    { 498, 498 },
    { 499, 499 },
    { 500, 500 },
    { 501, 501 },
    { 502, 502 },
    { 503, 503 },
    { 504, 504 },
    { 505, 505 },
    { 506, 506 },
    { 507, 507 },
    { 508, 508 },
    { 509, 509 },
    { 510, 510 },
    { 511, 511 },
    { 512, 512 },
    { 513, 513 },
    { 514, 514 },
    { 515, 515 },
    { 516, 516 },
    { 517, 517 },
    { 518, 518 },
    { 519, 519 },
    { 520, 520 },
    { 521, 521 },
    { 522, 522 },
    { 523, 523 },
    { 524, 524 },
    { 525, 525 },
    { 526, 526 },
    { 527, 527 },
    { 528, 528 },
    { 529, 529 },
    { 530, 530 },
    { 531, 531 },
    { 532, 532 },
    { 533, 533 },
    { 534, 534 },
    { 535, 535 },
    { 536, 536 },
    { 537, 537 },
    { 538, 538 },
    { 539, 539 },
    { 540, 540 },
    { 541, 541 },
    { 542, 542 },
    { 543, 543 },
    { 544, 544 },
    { 545, 545 },
    { 546, 546 },
    { 547, 547 },
    { 548, 548 },
    { 549, 549 },
    { 550, 550 },
    { 551, 551 },
    { 552, 552 },
    { 553, 553 },
    { 554, 554 },
    { 555, 555 },
    { 556, 556 },
    { 557, 557 },
    { 558, 558 },
    { 559, 559 },
    { 560, 560 },
    { 561, 561 },
    { 562, 562 },
    { 563, 563 },
    { 564, 564 },
    { 565, 565 },
    { 566, 566 },
    { 567, 567 },
    { 568, 568 },
    { 569, 569 },
    { 570, 570 },
    { 571, 571 },
    { 572, 572 },
    { 573, 573 },
    { 574, 574 },
    { 575, 575 },
    { 576, 576 },
    { 577, 577 },
    { 578, 578 },
    { 579, 579 },
    { 580, 580 },
    { 581, 581 },
    { 582, 582 },
    { 583, 583 },
    { 584, 584 },
    { 585, 585 },
    { 586, 586 },
    { 587, 587 },
    { 588, 588 },
    { 589, 589 },
    { 590, 590 },
    { 591, 591 },
    { 592, 592 },
    { 593, 593 },
    { 594, 594 },
    { 595, 595 },
    { 596, 596 },
    { 597, 597 },
    { 598, 598 },
    { 599, 599 },
    { 600, 600 },
    { 601, 601 },
    { 602, 602 },
    { 603, 603 },
    { 604, 604 },
    { 605, 605 },
    { 606, 606 },
    { 607, 607 },
    { 608, 608 },
    { 609, 609 },
    { 610, 610 },
    { 611, 611 },
    { 612, 612 },
    { 613, 613 },
    { 614, 614 },
    { 615, 615 },
    { 616, 616 },
    { 617, 617 },
    { 618, 618 },
    { 619, 619 },
    { 620, 620 },
    { 621, 621 },
    { 622, 622 },
    { 623, 623 },
    { 624, 624 },
    { 625, 625 },
    { 626, 626 },
    { 627, 627 },
    { 628, 628 },
    { 629, 629 },
    { 630, 630 },
    { 631, 631 },
    { 632, 632 },
    { 633, 633 },
    { 634, 634 },
    { 635, 635 },
    { 636, 636 },
    { 637, 637 },
    { 638, 638 },
    { 639, 639 },
    { 640, 640 },
    { 641, 641 },
    { 642, 642 },
    { 643, 643 },
    { 644, 644 },
    { 645, 645 },
    { 646, 646 },
    { 647, 647 },
    { 648, 648 },
    { 649, 649 },
    { 650, 650 },
    { 651, 651 },
    { 652, 652 },
    { 653, 653 },
    { 654, 654 },
    { 655, 655 },
    { 656, 656 },
    { 657, 657 },
    { 658, -1 }
};
short game_nls_index_g[368][2] = {
    { 333, -1 },
    { 334, -1 },
    { 335, -1 },
    { 336, -1 },
    { 337, -1 },
    { 342, -1 },
    { 342, -1 },
    { 343, -1 },
    { 421, -1 },
    { 422, -1 },
    { 430, 431 },
    { 435, -1 },
    { 436, 437 },
    { 438, 439 },
    { 440, -1 },
    { 442, -1 },
    { 318, -1 },
    { 319, 320 },
    { 321, -1 },
    { 322, -1 },
    { 323, -1 },
    { 326, -1 },
    { 328, -1 },
    { 332, -1 },
    { 374, 375 },
    { 376, -1 },
    { 382, 383 },
    { 384, -1 },
    { 385, -1 },
    { 390, -1 },
    { 392, -1 },
    { 394, 395 },
    { 444, -1 },
    { 448, 449 },
    { 450, 451 },
    { 452, 453 },
    { 456, 457 },
    { 458, -1 },
    { 459, 460 },
    { 461, 462 },
    { 463, 464 },
    { 467, 468 },
    { 469, -1 },
    { 474, 475 },
    { 100, -1 },
    { 101, -1 },
    { 102, -1 },
    { 103, -1 },
    { 107, 108 },
    { 109, 110 },
    { 111, -1 },
    { 117, 118 },
    { 121, 122 },
    { 126, 127 },
    { 128, -1 },
    { 133, 134 },
    { 398, -1 },
    { 399, -1 },
    { 400, -1 },
    { 401, -1 },
    { 402, -1 },
    { 403, 404 },
    { 405, -1 },
    { 407, -1 },
    { 408, -1 },
    { 411, 412 },
    { 417, -1 },
    { 419, 420 },
    { 344, -1 },
    { 347, -1 },
    { 348, -1 },
    { 351, -1 },
    { 353, -1 },
    { 355, -1 },
    { 357, -1 },
    { 360, -1 },
    { 365, -1 },
    { 368, -1 },
    { 370, -1 },
    { 371, -1 },
    { 44, -1 },
    { 48, 49 },
    { 50, -1 },
    { 51, -1 },
    { 52, -1 },
    { 55, -1 },
    { 57, -1 },
    { 58, -1 },
    { 61, 62 },
    { 66, -1 },
    { 67, 68 },
    { 69, 70 },
    { 280, -1 },
    { 281, 282 },
    { 283, -1 },
    { 284, 285 },
    { 286, -1 },
    { 288, 289 },
    { 290, -1 },
    { 291, 292 },
    { 212, -1 },
    { 213, 214 },
    { 215, -1 },
    { 220, 221 },
    { 222, -1 },
    { 223, -1 },
    { 224, -1 },
    { 225, -1 },
    { 176, -1 },
    { 177, -1 },
    { 178, -1 },
    { 181, -1 },
    { 182, -1 },
    { 185, 186 },
    { 187, -1 },
    { 250, 251 },
    { 252, 253 },
    { 254, -1 },
    { 255, -1 },
    { 258, 259 },
    { 264, 265 },
    { 266, 267 },
    { 268, -1 },
    { 269, 270 },
    { 271, 272 },
    { 273, -1 },
    { 274, -1 },
    { 277, -1 },
    { 278, 279 },
    { 293, 294 },
    { 298, 299 },
    { 300, -1 },
    { 301, -1 },
    { 302, 303 },
    { 304, 305 },
    { 306, -1 },
    { 307, 308 },
    { 309, 310 },
    { 311, 312 },
    { 313, -1 },
    { 316, -1 },
    { 188, 189 },
    { 190, -1 },
    { 191, 192 },
    { 193, 194 },
    { 195, 196 },
    { 199, -1 },
    { 200, 201 },
    { 204, 205 },
    { 208, -1 },
    { 209, -1 },
    { 210, -1 },
    { 211, -1 },
    { 0, -1 },
    { 3, -1 },
    { 6, -1 },
    { 8, 9 },
    { 10, 11 },
    { 12, 13 },
    { 14, 15 },
    { 16, 17 },
    { 18, 19 },
    { 137, -1 },
    { 140, -1 },
    { 143, -1 },
    { 146, -1 },
    { 147, -1 },
    { 148, -1 },
    { 149, -1 },
    { 150, -1 },
    { 151, -1 },
    { 152, -1 },
    { 155, -1 },
    { 156, -1 },
    { 157, -1 },
    { 158, -1 },
    { 159, -1 },
    { 163, 164 },
    { 165, -1 },
    { 166, -1 },
    { 167, 168 },
    { 169, -1 },
    { 170, -1 },
    { 171, -1 },
    { 172, -1 },
    { 71, -1 },
    { -1, -1 },
    { 76, -1 },
    { 77, 78 },
    { 79, 80 },
    { 83, -1 },
    { 86, -1 },
    { 87, -1 },
    { 88, -1 },
    { 92, -1 },
    { 93, -1 },
    { 96, -1 },
    { 98, 99 },
    { 477, 478 },
    { 479, -1 },
    { 480, -1 },
    { 484, 485 },
    { 488, -1 },
    { 490, 491 },
    { 494, 495 },
    { 496, 496 },
    { 497, 497 },
    { 498, 498 },
    { 499, 499 },
    { 500, 500 },
    { 501, 501 },
    { 502, 502 },
    { 503, 503 },
    { 504, 504 },
    { 505, 505 },
    { 506, 506 },
    { 507, 507 },
    { 508, 508 },
    { 509, 509 },
    { 510, 510 },
    { 511, 511 },
    { 512, 512 },
    { 513, 513 },
    { 514, 514 },
    { 515, 515 },
    { 516, 516 },
    { 517, 517 },
    { 518, 518 },
    { 519, 519 },
    { 520, 520 },
    { 521, 521 },
    { 522, 522 },
    { 523, 523 },
    { 524, 524 },
    { 525, 525 },
    { 526, 526 },
    { 527, 527 },
    { 528, 528 },
    { 529, 529 },
    { 530, 530 },
    { 531, 531 },
    { 532, 532 },
    { 533, 533 },
    { 534, 534 },
    { 535, 535 },
    { 536, 536 },
    { 537, 537 },
    { 538, 538 },
    { 539, 539 },
    { 540, 540 },
    { 541, 541 },
    { 542, 542 },
    { 543, 543 },
    { 544, 544 },
    { 545, 545 },
    { 546, 546 },
    { 547, 547 },
    { 548, 548 },
    { 549, 549 },
    { 550, 550 },
    { 551, 551 },
    { 552, 552 },
    { 553, 553 },
    { 554, 554 },
    { 555, 555 },
    { 556, 556 },
    { 557, 557 },
    { 558, 558 },
    { 559, 559 },
    { 560, 560 },
    { 561, 561 },
    { 562, 562 },
    { 563, 563 },
    { 564, 564 },
    { 565, 565 },
    { 566, 566 },
    { 567, 567 },
    { 568, 568 },
    { 569, 569 },
    { 570, 570 },
    { 571, 571 },
    { 572, 572 },
    { 573, 573 },
    { 574, 574 },
    { 575, 575 },
    { 576, 576 },
    { 577, 577 },
    { 578, 578 },
    { 579, 579 },
    { 580, 580 },
    { 581, 581 },
    { 582, 582 },
    { 583, 583 },
    { 584, 584 },
    { 585, 585 },
    { 586, 586 },
    { 587, 587 },
    { 588, 588 },
    { 589, 589 },
    { 590, 590 },
    { 591, 591 },
    { 592, 592 },
    { 593, 593 },
    { 594, 594 },
    { 595, 595 },
    { 596, 596 },
    { 597, 597 },
    { 598, 598 },
    { 599, 599 },
    { 600, 600 },
    { 601, 601 },
    { 602, 602 },
    { 603, 603 },
    { 604, 604 },
    { 605, 605 },
    { 606, 606 },
    { 607, 607 },
    { 608, 608 },
    { 609, 609 },
    { 610, 610 },
    { 611, 611 },
    { 612, 612 },
    { 613, 613 },
    { 614, 614 },
    { 615, 615 },
    { 616, 616 },
    { 617, 617 },
    { 618, 618 },
    { 619, 619 },
    { 620, 620 },
    { 621, 621 },
    { 622, 622 },
    { 623, 623 },
    { 624, 624 },
    { 625, 625 },
    { 626, 626 },
    { 627, 627 },
    { 628, 628 },
    { 629, 629 },
    { 630, 630 },
    { 631, 631 },
    { 632, 632 },
    { 633, 633 },
    { 634, 634 },
    { 635, 635 },
    { 636, 636 },
    { 637, 637 },
    { 638, 638 },
    { 639, 639 },
    { 640, 640 },
    { 641, 641 },
    { 642, 642 },
    { 643, 643 },
    { 644, 644 },
    { 645, 645 },
    { 646, 646 },
    { 647, 647 },
    { 648, 648 },
    { 649, 649 },
    { 650, 650 },
    { 651, 651 },
    { 652, 652 },
    { 653, 653 },
    { 654, 654 },
    { 655, 655 },
    { 656, 656 },
    { 657, 657 },
    { 658, -1 }
};

// by point_type and pattern: the phrase, and 1 or 0 for a purpose that is gone
static int game_nls_point[17][12][2] = {
    {
        { 0 },
        { 1 },
        { 2, 1 },
        { 3, 1 },
        { 4, 1 },
        { 5, 1 },
        { 6, 1 },
        { 7, 1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 8 },
        { 9, 1 },
        { 10, 1 },
        { 11, 1 },
        { 12, 1 },
        { 13, 1 },
        { 14, 1 },
        { 15, 1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 16, 1 },
        { 17 },
        { 18, 1 },
        { 19, 1 },
        { 20, 1 },
        { 21, 1 },
        { 22 },
        { 23, 1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 24, 1 },
        { 25 },
        { 26, 1 },
        { 27 },
        { 28, 1 },
        { 29, 1 },
        { 30 },
        { 31, 1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 32 },
        { 33, 1 },
        { 34 },
        { 35 },
        { 36, 1 },
        { 37, 1 },
        { 38 },
        { 39, 1 },
        { 40 },
        { 41, 1 },
        { 42, 1 },
        { 43, 1 }
    },
    {
        { 44, 1 },
        { 45 },
        { 46 },
        { 47 },
        { 48 },
        { 49, 1 },
        { 50 },
        { 51, 1 },
        { 52 },
        { 53 },
        { 54, 1 },
        { 55, 1 }
    },
    {
        { 56, 1 },
        { 57 },
        { 58, 1 },
        { 59, 1 },
        { 60 },
        { 61, 1 },
        { 62 },
        { 63, 1 },
        { 64 },
        { 65, 1 },
        { 66, 1 },
        { 67, 1 }
    },
    {
        { 68 },
        { 69, 1 },
        { 70, 1 },
        { 71 },
        { 72, 1 },
        { 73, 1 },
        { 74, 1 },
        { 75, 1 },
        { 76 },
        { 77 },
        { 78, 1 },
        { 79, 1 }
    },
    {
        { 80 },
        { 81 },
        { 82 },
        { 83 },
        { 84 },
        { 85 },
        { 86, 1 },
        { 87, 1 },
        { 88 },
        { 89 },
        { 90, 1 },
        { 91 }
    },
    {
        { 92 },
        { 93, 1 },
        { 94 },
        { 95, 1 },
        { 96, 1 },
        { 97, 1 },
        { 98, 1 },
        { 99, 1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 100 },
        { 101, 1 },
        { 102 },
        { 103, 1 },
        { 104, 1 },
        { 105 },
        { 106, 1 },
        { 107, 1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 108 },
        { 109 },
        { 110 },
        { 111 },
        { 112 },
        { 113 },
        { 114, 1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 115, 1 },
        { 116, 1 },
        { 117 },
        { 118, 1 },
        { 119, 1 },
        { 120 },
        { 121 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 122 },
        { 123, 1 },
        { 124, 1 },
        { 125, 1 },
        { 126 },
        { 127, 1 },
        { 128 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    },
    {
        { 129, 1 },
        { 130, 1 },
        { 131, 1 },
        { 132, 1 },
        { 133, 1 },
        { 134, 1 },
        { 135, 1 },
        { 136, 1 },
        { 137, 1 },
        { 138, 1 },
        { 139, 1 },
        { 140, 1 }
    },
    {
        { 141, 1 },
        { 142, 1 },
        { 143, 1 },
        { 144, 1 },
        { 145, 1 },
        { 146 },
        { 147, 1 },
        { 148 },
        { 149, 1 },
        { 150, 1 },
        { 151, 1 },
        { 152, 1 }
    },
    {
        { 153, 1 },
        { 154, 1 },
        { 155, 1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 },
        { -1, -1 }
    }
};
static int game_nls_before[] = { 156, 157, 158, 159, 160, 161 };

// at the start of a game, by the games that both sides have won
static int game_nls_game[7][7] = {
    { 162, 163, 165, 168, 172, 177, -1 },
    { 163, 164, 166, 169, 173, 178, -1 },
    { 165, 166, 167, 170, 174, 179, -1 },
    { 168, 169, 170, 171, 175, 180, -1 },
    { 172, 173, 174, 175, 176, 181, -1 },
    { 177, 178, 179, 180, 181, 182, 183 },
    { -1, -1, -1, -1, -1, 183, 184 }
};

static int game_nls_etc[] = { 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197 };

// at the end of the match, by the games that the loser has won in the last set
static int game_nls_win[] = { 198, 199, 200, 201, 202, 203, 204 };
static int game_nls_man2wowan[] = { };    // empty and not used in the original either

/*
================
game_NrtInit

Forgets what has been said, at the start of a match. The first phrase of each kind is left to chance
================
*/
void game_NrtInit(Game *game)
{
    int i;

    for (i = 0; i < 21; i++) {
        game->nrt.normal_cnt[i] = RANDOM() % 3;
        game->nrt.cont_cnt[i] = RANDOM() % 1;
        game->nrt.last_pattern[i] = -1;
    }
    game->nrt.last_point_type = -1;
    game->nrt.info.shot_type = 0;
    game->nrt.info.spin_type = 0;
    game->nrt.info.drop_shot = 0;
    game->nrt.info.lob_shot = 0;
    game->nrt.info.fore_sgn = 0;
    game->nrt.info.shot_cnt = 0;
    game->nrt.info.get_cont = 0;
    game->nrt.info.serve_ace_num = 0;
    game->nrt.info.last_emotion_index = 0;
    game->nrt.info.last_before_index = 0;
    game->nrt.info.last_game_index = 0;
    game->nrt.info.keep = 0;
}

/*
================
game_NrtPlay

Says phrase index about a player. In English, phrase 13 is about the opponent, and it is left out when that is a man and a
woman
================
*/
void game_NrtPlay(Game *game, int plyr_no, int index)
{
    PLYR *plyr;
    int woman = 0;
    int tmp_index;
    short *nls_index;

    plyr = &game->plyr[plyr_no];
    if (game->language == 1 && index == 13) {
        plyr = plyr->opp_plyr;
        if (!game->is_singles) {
            if (PLYR_IsMale(plyr) != PLYR_IsMale(plyr->pair)) {
                return;
            }
        }
    }
    woman = !PLYR_IsMale(plyr);
    switch (game->language) {
    case 0:
        nls_index = game_nls_index_j[index];
        break;
    case 1:
        nls_index = game_nls_index_e[index];
        break;
    case 2:
        nls_index = game_nls_index_f[index];
        break;
    case 3:
        nls_index = game_nls_index_g[index];
        break;
    }
    tmp_index = nls_index[woman];
    if (tmp_index < 0) {
        tmp_index = nls_index[0];
    }
    if (tmp_index >= 0 && tmp_index < 659) {
        Sound_RequestVagPlay(tmp_index);
    }
}

/*
================
game_NrtGetVoiceSize

Returns the length of the recording that game_NrtPlay would play, in bytes
================
*/
int game_NrtGetVoiceSize(Game *game, int plyr_no, int index)
{
    int sex;
    int tmp_index;
    short *nls_index;

    sex = !PLYR_IsMale(&game->plyr[plyr_no]);

    switch (game->language) {
    case 0:
        nls_index = game_nls_index_j[index];
        break;
    case 1:
        nls_index = game_nls_index_e[index];
        break;
    case 2:
        nls_index = game_nls_index_f[index];
        break;
    case 3:
        nls_index = game_nls_index_g[index];
        break;
    }
    tmp_index = nls_index[sex];
    if (tmp_index < 0) {
        tmp_index = nls_index[0];
    }

    return DSOUND_GetVoiceSize(tmp_index);
}

/*
================
game_NrtGameStart

Says how many games each side has won
================
*/
void game_NrtGameStart(Game *game)
{
    static int i;
    int game_cnt_1;
    int game_cnt_2;
    int big_cnt;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int small_cnt;    // unused as well
    int cur_set;
    int index;

    cur_set = CURRENT_SET(&game->score);
    game->nrt.last_point_type = -1;

    game_cnt_1 = game->score.game_cnt[cur_set][0];
    game_cnt_2 = game->score.game_cnt[cur_set][1];

    if (game_cnt_1 == 0 && game_cnt_2 == 0 && cur_set) {
        return;
    }
    index = game_nls_game[game_cnt_1][game_cnt_2];
    if (index == 174) {
        return;
    }
    if (index == 163 && game->score.set_compo) {
        if (game->record[0].break_pnt_won + game->record[1].break_pnt_won != 1) {
            return;
        }
    }
    if (index == 166 && game->score.set_compo) {
        if (game->record[0].break_pnt_won + game->record[1].break_pnt_won != 1) {
            return;
        }
    }
    if (index == 163 && game->nrt.info.keep) {
        index = game_nls_etc[0];
    }

    game_NrtPlay(game, 0, index);
}

/*
================
game_NrtSetInfo

Notes how a player hit the ball, in case the shot wins or loses the point
================
*/
void game_NrtSetInfo(Game *game, int plyr_no)
{
    PLYR *plyr;
    PANM *panm;

    panm = &game->panm[plyr_no];
    plyr = &game->plyr[plyr_no];

    game->nrt.info.plyr_no = plyr_no;
    game->nrt.info.shot_type = plyr->shot_type;
    game->nrt.info.spin_type = plyr->spin_type;
    game->nrt.info.drop_shot = plyr->drop_shot;
    game->nrt.info.lob_shot = plyr->lob_shot;
    game->nrt.info.fore_sgn = plyr->fore_sgn;
    game->nrt.info.charge_cnt = plyr->charge_cnt_rec;
    game->nrt.info.power = plyr->power;
    game->nrt.info.shot_cnt = game->shot_cnt;
    game->nrt.info.out = 0;
    game->nrt.info.net = 0;
    game->nrt.info.fault = 0;
    if (plyr->opp_plyr->pair) {
        game->nrt.info.passing = 0;
    } else {
        if (fabsf(plyr->opp_plyr->p.z) <= 7.4f) {
            game->nrt.info.passing = 1;
        } else {
            game->nrt.info.passing = 0;
        }
    }
    game->nrt.info.is_line = CORT_IsGiriGiriIn(game->ball.drop_p.x, game->ball.drop_p.z, 0.2f);

    if (fabsf(game->ball.v.x) >= fabsf(game->ball.v.z)) {
        game->nrt.info.sharp_angle = 1;
    } else {
        game->nrt.info.sharp_angle = 0;
    }
    if (panm->index == 188) {
        game->nrt.info.dunk_smash = 1;
    } else {
        game->nrt.info.dunk_smash = 0;
    }

    if (panm->index == 172 || panm->index == 182) {
        game->nrt.info.jumping_volley = 1;
    } else {
        game->nrt.info.jumping_volley = 0;
    }
}

/*
================
game_NrtSetInfoOut

Notes how the ball went wrong. plyr_no is not used
================
*/
void game_NrtSetInfoOut(Game *game, int plyr_no, int out, int net, int fault)
{
    game->nrt.info.out = out;
    game->nrt.info.net = net;
    game->nrt.info.fault = fault;
}

/*
================
game_NrtGetPointPattern

Chooses among the phrases for a kind of point, and moves on to the next one
================
*/
int game_NrtGetPointPattern(Game *game, int plyr_no, int point_type)
{
    int index;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int pattern;
    int num;    // unused as well
    PLYR *plyr;

    plyr = &game->plyr[plyr_no];

    if (point_type == 16) {
        pattern = game->nrt.normal_cnt[point_type];
        game->nrt.normal_cnt[point_type] = (game->nrt.normal_cnt[point_type] + 1) % 3;
    } else if ((game->nrt.last_pattern[point_type] == 1 || game->nrt.last_pattern[point_type] == 3
            || game->nrt.last_pattern[point_type] == 5)
            && (game->nrt.info.charge_cnt == 20 || (game->nrt.info.charge_cnt >= 10 && point_type == 10)
            || (game->nrt.info.charge_cnt >= 15 && point_type == 4))) {
        pattern = 6;
    } else {
        if (game->nrt.last_point_type == point_type) {
            pattern = game->nrt.cont_cnt[point_type] + 4;
            game->nrt.cont_cnt[point_type] = (game->nrt.cont_cnt[point_type] + 1) % 2;
        } else {
            switch (point_type) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
                pattern = game->nrt.normal_cnt[point_type];
                game->nrt.normal_cnt[point_type] = (game->nrt.normal_cnt[point_type] + 1) % 4;
                break;
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 14:
            case 15:
                pattern = game->nrt.normal_cnt[point_type];
                game->nrt.normal_cnt[point_type] = (game->nrt.normal_cnt[point_type] + 1) % 5;
                if (pattern >= 4) {
                    pattern = plyr->save.type + 8;
                }
                break;
            case 16:
                break;
            }
        }
    }

    if (point_type != 13 && point_type != 12) {
        if (game->phase_after_replay == 27 && game->nrt.last_pattern[point_type] != 7) {
            pattern = 7;
        }
    }

    return pattern;
}

/*
================
game_NrtGetPointType

Returns what kind of point it was, or -1 for a fault
================
*/
int game_NrtGetPointType(Game *game, int plyr_no)
{
    int type;

    if (game->nrt.info.fault) {
        type = -1;
    } else if (game->nrt.info.net) {
        type = 12;
    } else if (game->nrt.info.out) {
        type = 13;
    } else if (game->nrt.info.shot_type == 3) {
        if (game->nrt.info.spin_type == 0) {
            type = 1;
        } else {
            type = 0;
        }
        game->nrt.info.serve_ace_num++;
    } else if (game->nrt.info.shot_cnt == 1) {
        type = 2;
    } else if (game->nrt.info.shot_cnt >= 10) {
        if (game->get_team == 0) {
            type = 14;
        } else {
            type = 15;
        }
    } else if (game->nrt.info.lob_shot) {
        type = 10;
    } else if (game->nrt.info.drop_shot) {
        type = 8;
    } else {
        switch (game->nrt.info.shot_type) {
        case 2:
            type = 3;
            break;
        case 1:
            type = 4;
            break;
        case 0:
            if (game->nrt.info.passing) {
                type = 9;
            } else {
                switch (game->nrt.info.spin_type) {
                case 0:
                    type = 5;
                    break;
                case 2:
                    type = 6;
                    break;
                case 1:
                    type = 7;
                    break;
                }
            }
        }
    }
    if (game->nrt.info.is_line) {
        type = 11;
    }

    switch (type) {
    case 12:
    case 13:
    case 15:
        break;
    default:
        if (game->nrt.info.sharp_angle) {
            type = 16;
        }
    }
    return type;
}

/*
================
game_NrtGetGameIndex

Returns the phrase for the end of a game, or -1. info.keep is set when the server has won it
================
*/
int game_NrtGetGameIndex(Game *game)
{
    int index = -1;
    int server;
    int reciever;
    int point_1;
    int point_2;
    int game_cnt_1;
    int game_cnt_2;
    int cur_set;
    PLYR *plyr;    // only set

    if (game->is_singles) {
        server = game->score.server;
    } else {
        if (game->score.server & 2) {
            server = 1;
        } else {
            server = 0;
        }
    }
    reciever = server ^ 1;
    plyr = &game->plyr[server];

    cur_set = CURRENT_SET(&game->score);
    point_1 = game->score.point[server];
    point_2 = game->score.point[reciever];
    game_cnt_1 = game->score.game_cnt[cur_set][0];
    game_cnt_2 = game->score.game_cnt[cur_set][1];
    if (point_1 == 0 || point_2 == 0) {
        if (game->get_team == server && game_cnt_1 + game_cnt_2 == 0) {
            index = game_nls_etc[6];
        } else {
            index = game_nls_etc[7];
        }
    } else if (game->get_team == server) {
        game->nrt.info.keep = 1;
        if (point_2 < 2) {
            index = game_nls_etc[12];
        }
    } else {
        game->nrt.info.keep = 0;
        if (point_1 < 2) {
            index = game_nls_etc[12];
        }
    }

    return index;
}

/*
================
game_NrtWin

The last words of a match. In the world tour they are about player 0, who may have lost

BUG: total_set is the greatest number of sets. When the match is over before that, the set after the last one is looked
at, with no games in it
================
*/
void game_NrtWin(Game *game, int status)
{
    int index;
    int game_cnt;
    int game_cnt_0;
    int game_cnt_1;
    int plyr_no;

    game_cnt_0 = game->score.game_cnt[game->score.total_set - 1][0];
    game_cnt_1 = game->score.game_cnt[game->score.total_set - 1][1];
    game_cnt = MIN(game_cnt_0, game_cnt_1);

    if (game_cnt == game_cnt_1) {
        plyr_no = 0;
    } else {
        plyr_no = 1;
    }
    game_cnt = MIN(6, game_cnt);

    index = game_nls_win[game_cnt];

    if (game->game_mode == 1) {
        if (game_cnt_0 < game_cnt_1) {
            // nothing under this test in the release
        } else if (game->round_no == 5) {
            index = game_nls_etc[8];
        }
        plyr_no = 0;
    }

    Sound_RequestVagPlay(-30);
    game_NrtPlay(game, plyr_no, index);
}

/*
================
game_NrtPoint

Comments on the point that has just been played: a phrase for the kind of point, or for the game that it has decided. With
timing 1, half a second later
================
*/
void game_NrtPoint(Game *game, int timing)
{
    int pattern;
    int type;
    int tmp_timing;    // only set
    int index;
    int tmp_index;
    int plyr_no;

    plyr_no = game->nrt.info.plyr_no;

    if (game->phase_after_replay == 34) {
        game_NrtWin(game, 0);
        return;
    }

    type = game_NrtGetPointType(game, plyr_no);
    pattern = game_NrtGetPointPattern(game, plyr_no, type);
    if (type < 0 || pattern < 0) {
        return;
    }

    tmp_timing = game_nls_point[type][pattern][1];
    index = game_nls_point[type][pattern][0];

    switch (type) {
    case 12:
    case 13:
    case 15:
        break;
    default:
        if (game->nrt.info.dunk_smash) {
            index = game_nls_etc[10];
        }
        if (game->nrt.info.jumping_volley && pattern < 6) {
            index = game_nls_etc[9];
        }
    }
    if (pattern == 7 || game->phase_after_replay == 27) {
        tmp_index = game_NrtGetGameIndex(game);
        if (tmp_index >= 0 && tmp_index != game->nrt.info.last_game_index) {
            index = tmp_index;
        }
        game->nrt.info.last_game_index = index;
    }

    if (timing == 1) {
        Sound_RequestVagPlay(-30);
    }
    game_NrtPlay(game, plyr_no, 367);
    game_NrtPlay(game, plyr_no, index);

    if (game->nrt.info.last_get_team == game->get_team) {
        game->nrt.info.get_cont++;
    } else {
        game->nrt.info.get_cont = 0;
    }
    game->nrt.info.last_get_team = game->get_team;

    game->nrt.last_point_type = type;
    game->nrt.last_pattern[type] = pattern;
}

/*
================
game_NrtEmotion

Comments on what a player does after a point. Only after an even number of points in the game
================
*/
void game_NrtEmotion(Game *game, int plyr_no)
{
    int index = -1;
    int point_1;
    int point_2;

    point_1 = game->score.point[0];
    point_2 = game->score.point[1];

    if ((point_1 + point_2) % 2 == 1) {
        return;
    }

    switch (game->emotion_anm_no[plyr_no]) {
    case 246:
    case 247:
    case 248:
        index = game_nls_etc[1];
        break;
    case 250:
    case 251:
        index = game_nls_etc[2];
        break;
    case 252:
    case 264:
    case 280:
        index = game_nls_etc[3];
        break;
    }

    if (index >= 0 && game->nrt.info.last_emotion_index != index) {
        game->nrt.info.last_emotion_index = index;

        game_NrtPlay(game, plyr_no, index);
    }
}

/*
================
game_NrtBeforeServe

Comments on the situation before a service: 158 a concentrated server; 159 and 160 a second service under pressure; 157 two
points in a row against the server, only if all players are of one sex; 161 after every second ace while the server
leads; 156 a set point against the server.

BUG: in doubles, server is a team, but plyr[1] belongs to team 0
================
*/
void game_NrtBeforeServe(Game *game, int dummy)
{
    int game_cnt_1;
    int game_cnt_2;
    int cur_set;
    int index = -1;
    int server;
    int reciever;
    PLYR *plyr;
    int i;
    int j;

    if (game->is_singles) {
        server = game->score.server;
    } else {
        if (game->score.server & 2) {
            server = 1;
        } else {
            server = 0;
        }
    }
    reciever = server ^ 1;

    plyr = &game->plyr[server];

    cur_set = CURRENT_SET(&game->score);

    game_cnt_1 = game->score.point[server];
    game_cnt_2 = game->score.point[reciever];

    if (game_cnt_1 + game_cnt_2 == 0) {
        return;
    }

    printf("CONCENT [%f]\n", plyr->concentration);

    if (plyr->concentration > 0.8) {
        Sound_RequestVagPlay(-100);
        index = game_nls_before[2];
    } else if (game->score.second_service) {
        if (Score_WhoseGamePoint(&game->score) == reciever) {
            index = game_nls_before[3];
        } else if (game_cnt_2 >= 3 && game_cnt_1 == 0) {
            index = game_nls_before[4];
        }
    } else {
        if (game->nrt.info.last_get_team != server && game->nrt.info.get_cont == 1) {
            for (i = j = 0; i < game->plyr_num; i++) {
                if (PLYR_IsMale(&game->plyr[i])) {
                    j++;
                }
            }
            if (j == 0 || j == game->plyr_num) {
                index = game_nls_before[1];
            }
        }
        if ((game->nrt.last_point_type == 1 || game->nrt.last_point_type == 0) && game_cnt_1 > game_cnt_2
                && !(game->nrt.info.serve_ace_num & 1)) {
            index = game_nls_before[5];
        }
        if (Score_WhoseSetPoint(&game->score) == reciever) {
            index = game_nls_before[0];
        }
    }

    if (index >= 0 && game->nrt.info.last_before_index != index) {
        game->nrt.info.last_before_index = index;
        game_NrtPlay(game, plyr->no, index);
    }
}

/*
================
game_NrtEtc
================
*/
void game_NrtEtc(Game *game, int status)
{
}
