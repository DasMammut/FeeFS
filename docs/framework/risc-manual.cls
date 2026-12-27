\NeedsTeXFormat{LaTeX2e}[2022-11-01]
\ProvidesClass{risc-manual}[2026/12/27 Personal adaptation of the engineering manual class]
\RequirePackage{iftex}
\RequireLuaTeX
\LoadClass[11pt,a4paper,oneside,openany]{book}
\RequirePackage[english]{babel}
\RequirePackage{amsmath}
\RequirePackage{risc-brand}
\RequirePackage{risc-tables}
\RequirePackage{risc-code}
\RequirePackage[pdflang=en,colorlinks,allcolors=RiscCopper,bookmarksopen]{hyperref}
\RequirePackage[english,nameinlink,noabbrev]{cleveref}
\urlstyle{same}
\setcounter{tocdepth}{1}
\setcounter{secnumdepth}{2}

\newcommand{\RiscMeta}[1]{\csname RiscMeta#1\endcsname}
\newcommand{\RiscFootLabel}{Technical Reference \enspace/\enspace Rev.\ \RiscMetarevision}
\newcommand{\RiscStart}{%
  \hypersetup{pdftitle={\RiscMetatitle},pdfauthor={\RiscMetaauthor},
    pdfsubject={\RiscMetasubtitle},
    pageanchor=false}%
  \begin{titlepage}
    \thispagestyle{empty}
    \vspace*{26mm}
    {\Large\bfseries\color{RiscCopper}\RiscMetaproject\par}
    \vspace{8mm}
    {\raggedright\bfseries\fontsize{29}{34}\selectfont\RiscMetaheading\par}
    {\large\color{RiscMuted}\RiscMetasubtitle\par}
    \vspace{6mm}\RiscRule\vspace{5mm}
    \begin{RiscTable}{l Y}
      \textbf{Author} & \RiscMetaauthor\\
      \textbf{Document} & \RiscMetaid\hfill Revision \RiscMetarevision\\
      \textbf{Date} & \RiscMetadate\\
      \textbf{Source baseline} & \texttt{\baselineShort}\\
    \end{RiscTable}
    \vfill
    {\small\url{https://github.com/DasMammut/FeeFS}\par}
  \end{titlepage}
  \frontmatter
  \hypersetup{pageanchor=true}%
}
