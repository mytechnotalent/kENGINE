" kENGINE Vim setup: 2-space C style and clang-format on save.
" Load it with `set exrc` in your ~/.vimrc, or run `:source .exrc`.

function! s:FormatC() abort
  if !executable('clang-format')
    return
  endif
  let l:view = winsaveview()
  let l:out = systemlist('clang-format', getline(1, '$'))
  if v:shell_error == 0
    silent call setline(1, l:out)
    if len(l:out) < line('$')
      silent execute (len(l:out) + 1) . ',$delete _'
    endif
  endif
  call winrestview(l:view)
endfunction

augroup kengine_c_format
  autocmd!
  autocmd BufReadPost,BufNewFile *.c,*.h setlocal tabstop=2 shiftwidth=2 expandtab
  autocmd BufWritePre *.c,*.h call s:FormatC()
augroup END
