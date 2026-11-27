% LabDSTresponse.cls -- response-to-reviewers letter for LabDST articles.
% Local stand-in written by Team 2 because the course class file was not in our template
% package. It provides the commands named in the review checklist (\LabDSTcomment, \rln,
% \rlns) and reads line, section, table, figure and equation labels from the article's
% .aux file through the xr package.
%
% Usage:
%   \documentclass{LabDSTresponse}
%   \LabDSTpaper{../Equipo 2 - cuarto corte/Equipo 2 - cuarto corte}  % article .aux, without extension
%   \LabDSTtitle{...}\LabDSTteam{...}\LabDSTcut{...}
%   \begin{document}\LabDSTmaketitle ...
%   \LabDSTcomment{<key>}{<location given by the reviewer>}{<verbatim comment>}{<A|P|N>}{<response>}
%   \rln{<linelabel>} -> "line N";  \rlns{<a>}{<b>} -> "lines N--M"
%   \rref{<label>} -> number of a section/table/figure; \req{<label>} -> "Eq. (n)"
\NeedsTeXFormat{LaTeX2e}
\ProvidesClass{LabDSTresponse}[2026/11/26 LabDST response letter (Team 2 stand-in)]
\LoadClass[10pt,letterpaper]{article}
\RequirePackage[utf8]{inputenc}
\RequirePackage[T1]{fontenc}
\DeclareUnicodeCharacter{03A9}{\ensuremath{\Omega}}
\DeclareUnicodeCharacter{2212}{\ensuremath{-}}
\RequirePackage{mathptmx}
\RequirePackage[margin=2.2cm]{geometry}
\RequirePackage{xr}
\RequirePackage{xcolor}
\RequirePackage{enumitem}
\RequirePackage{booktabs}
\RequirePackage{url}
\setlength{\parindent}{0pt}
\setlength{\parskip}{4pt}
% Line labels written by lineno in the article's .aux file. With IEEEtran two-column and
% lineno [switch], every \linelabel records the number of the line before the labeled text
% (checked for all 30 labels of the article), so one is added here.
\providecommand{\getpagewiselinenumber}[1]{\number\numexpr#1+1\relax}
\newcommand{\LabDSTpaper}[1]{\externaldocument[P-]{#1}}
\newcommand{\rln}[1]{line~\ref{P-#1}}
\newcommand{\rlns}[2]{lines~\ref{P-#1}--\ref{P-#2}}
\newcommand{\rref}[1]{\ref{P-#1}}
\newcommand{\req}[1]{Eq.~(\ref{P-#1})}
\def\@LabDSTtitle{}\def\@LabDSTteam{}\def\@LabDSTcut{}
\newcommand{\LabDSTtitle}[1]{\def\@LabDSTtitle{#1}}
\newcommand{\LabDSTteam}[1]{\def\@LabDSTteam{#1}}
\newcommand{\LabDSTcut}[1]{\def\@LabDSTcut{#1}}
\newcommand{\LabDSTmaketitle}{%
  {\centering{\Large\bfseries Response to Reviewers --- \@LabDSTcut\par}\vspace{3pt}
   {\large \@LabDSTteam\ $\cdot$ \@LabDSTtitle\par}\vspace{6pt}\hrule\vspace{6pt}}}
\newcounter{LabDSTA}\newcounter{LabDSTP}\newcounter{LabDSTN}
\newcommand{\LabDSTstatus}[1]{%
  \if A#1\stepcounter{LabDSTA}\textcolor{green!45!black}{\textbf{[A] Addressed}}\fi
  \if P#1\stepcounter{LabDSTP}\textcolor{orange!80!black}{\textbf{[P] Partially addressed}}\fi
  \if N#1\stepcounter{LabDSTN}\textcolor{red!70!black}{\textbf{[N] Not addressed (justified)}}\fi}
\newcommand{\LabDSTcomment}[5]{%
  \par\medskip\noindent{\large\bfseries #1}\quad{\small\itshape #2}\hfill\LabDSTstatus{#4}\par
  \nopagebreak\noindent\fcolorbox{black!30}{black!4}{\parbox{\dimexpr\linewidth-2\fboxsep-2\fboxrule}{\small
    \textbf{Reviewer comment (verbatim).}\par #3}}\par
  \noindent\textbf{Response.}\ #5\par}
\newcommand{\LabDSTsummary}{%
  \noindent Status of the observations: \arabic{LabDSTA} addressed, \arabic{LabDSTP} partially addressed,
  \arabic{LabDSTN} not addressed (justified).}
