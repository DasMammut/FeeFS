# Run from docs/ and retain the distribution's default TeX search path.
$ENV{'TEXINPUTS'} = './framework:' . ($ENV{'TEXINPUTS'} // '') . ':';
$pdf_mode = 4;
$lualatex = 'lualatex -no-shell-escape -interaction=nonstopmode -halt-on-error -file-line-error %O %S';
$out_dir = 'build';
$max_repeat = 8;
