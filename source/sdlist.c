/* ============================================================================
   sdlist.c  -  mod: Show_SD_list, with Finalized Scheme 4 3-Tab & High-Speed Flip
   ========================================================================== */

#include <gb/gb.h>
#include "ezgb_hw.h"
#include <gb/drawing.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gbdk/console.h>

#include "main.h"
#include "ff.h"
#include "UI.h"

#include "SD_operate.h"
#include "GBcard_OP.h"
#include "Bank_fun.h"

#include "RTC.h"
#include "ezcfg.h"
#include "list12.h"
UINT8 list8_scroll(UINT16 old_offset, UINT16 show_offset, UINT16 file_select) __banked;
#include "rommenu.h"
#include "savemgr.h"

#ifdef LANG_ZH
#include <gb/cgb.h>
#include "ui_zh.h"
#include "zh_bg.h"
#include "zh_str.h"
#include "s4_pages.h"
extern void browser_nav_reset_root(void) __banked;
extern void browser_nav_enter(UINT32 sclust) __banked;
extern void browser_nav_up(void) __banked;
extern UINT8 browser_open_cur_dir(UINT8 *stage_out) __banked;
#endif

#include "modbank.h"

extern UINT8 SD_buffer[0x200];
extern FM_FILE_FS *pFilename_buffer;
extern UINT16 game_folder_total;
extern UINT8 readdir_fail;
extern UINT8 readdir_stage;
extern UINT16 ROMBankCount_real;
extern TCHAR currentpath[MAX_path_len];
extern TCHAR currentpath_temp[MAX_path_len];
extern TCHAR lfname_temp[MAX_path_len];
extern enum CartridgeTypes m_Type;
extern BOOL m_bBattery;
extern BOOL m_bRTCPresent;
extern UINT8 m_iROMSize;
extern UINT8 m_iRAMSize;
extern UINT8 Header_Checksum;
extern UINT8 Read_file_end;
extern UINT8 is_lasttime;
extern FATFS EZcardFs;
extern FILINFO fileinfo;
extern DIR dir;
extern FIL gfil;
extern BYTE g_y;
extern BYTE g_x;

static char s_none[1] = "";
static char s_root[2] = "/";
static char s_saver[7] = "/SAVER";

#define KEY_DIR_DIV  2
#define KEY_HOLD_DELAY  19U

static
int mem_cmp (const void* dst, const void* src, BYTE cnt) {
	const BYTE *d = (const BYTE *)dst, *s = (const BYTE *)src;
	int r = 0;

	while (cnt-- && (r = *d++ - *s++) == 0) ;
	return r;
}
static
void mem_set (void* dst, int val, BYTE cnt) {
	BYTE *d = (BYTE*)dst;

	while (cnt--)
		*d++ = (BYTE)val;
}

void Show_SD_list(void) __banked
{
	FRESULT res;
	BYTE file_select;
	UINT16 show_offset;
	BYTE updata;
	BYTE keysrepeat;
	BYTE keydiv = 0;
	UINT8 keyhold = 0;
	UINT8 keynext = 0;
	UINT8 keystage = 0;
	UINT8 navstep = 1;
	UINT8 key_t = 0;
	UINT8 keymark = 0;
	UINT8 to_set = 0;
	UINT8 count_play = 0U;
	UINT16 scroll_from = 0;
	UINT8 save_flag;
	
	UINT8 save_size;	
	UINT8 namelen;
	UINT16 count;	
	
	UINT8 page_num;
	UINT8 try_level;
	UINT8 err_stage;
	UINT16 plen;
	TCHAR *pext;
	UINT8  rn, rsel, rdiv, rkey;
#ifdef LANG_ZH
	UINT8  rtop;
	UINT8  set_row = 0U;
	UINT8  lr_hold = 0U;
	UINT8  lr_t = 0U;
	UINT8  lr_next = 0U;
	UINT8  raw_pad, edge_pad;
#endif
	UINT16 rshift;
	TCHAR *rext;
	INT16  rpathlen;
	
	UINT8 BANK_index;
	UINT8 BANK_num;
	
	UINT32 shift;
	pFilename_buffer = (FM_FILE_FS*)0xa000;
	
	res = f_mount(&EZcardFs, s_none, 1);
	if( res != FR_OK)
	{
		Draw_Text(UI_ERR_SD_INIT, UI_LEN(UI_ERR_SD_INIT), 0, g_y); 
		while(1);
	}
#ifndef LANG_ZH
	else
	{
		Draw_Text(UI_OK_SD_INIT, UI_LEN(UI_OK_SD_INIT), 0, g_y);
	}
#endif
	cfg_boot();
	
	//check save info
	{	
		UINT8 is_autosave;	
					
		HW_BANK = SAVE_info_sram_bank;
		hw_set_page(A000Address_SRAM);
		save_flag = *((volatile UINT8 *)(FlashBase_SRAM+0));
		
		if(save_flag == 0xAAu){
			
				is_autosave = *((volatile UINT8 *)(FlashBase_SRAM+0x200));
				is_lasttime = *((volatile UINT8 *)(FlashBase_SRAM+0x202));

				save_size = *((volatile UINT8 *)(FlashBase_SRAM+1));
				*((volatile UINT8 *)(FlashBase_SRAM+0)) = 0;
				
				namelen =  *((volatile UINT8 *)(FlashBase_SRAM+0xF));
				if(namelen > MAX_path_len-1) namelen = MAX_path_len-1;
				
				for(count=0;count<namelen;count++)
				{
					currentpath_temp[count] = *((volatile UINT8 *)(FlashBase_SRAM+0x10+count));
				}
				
				currentpath_temp[namelen] =0;
				
				hw_set_page(A000Address_TF);
				res = f_mkdir_bank(s_saver);

				if(save_stamp_ok())
				{
					save_daily(currentpath_temp, (UINT8)save_size);
					Show_SAVE_info(save_size,is_autosave);				
					cfg_backup();
				}
		}
		HW_BANK = 0;
		hw_set_page(A000Address_TF);
	}
	
	currentpath[0] = '/';
	currentpath[1] = 0;
#ifdef LANG_ZH
	browser_nav_reset_root();
#endif

	Recently_Commit();

	if(cfg_fastlaunch())
	{
#ifdef LANG_ZH
		s4_draw_shell(0U, S4_BAR_SD, 1U, 1U);
#endif
		Show_loading();
		Save_filename();
		count_play = 0U;
		goto BOOT;
	}


refind_file:
	pad_take();
	ui_font = ui_font_cfg;
	g_y = 0;
	g_x = 0;
	page_num = 0;
	Read_file_end = 0;
#ifndef LANG_ZH
	Show_reading();
#endif
	
	for(try_level = 0U; try_level < 3U; try_level++)
	{
#ifdef LANG_ZH
		res = (FRESULT)browser_open_cur_dir(&err_stage);
#else
		hw_set_page(A000Address_TF);
		res = f_chdir(currentpath);
		err_stage = 1U;
		if(res == FR_OK)
		{
			res = f_opendir(&dir, currentpath);
			err_stage = 2U;
		}
#endif
		if(res == FR_OK) break;

		Show_error_info((UINT8)res, err_stage, (const char *)currentpath);
		if(currentpath[0] == '/' && currentpath[1] == 0)
			break;

		if(try_level == 0U)
		{
			plen = (UINT16)strlen(currentpath);
			while(plen > 1U && currentpath[plen - 1U] != '/') plen--;
			if(plen > 1U) currentpath[plen - 1U] = 0;
			else { currentpath[0] = '/'; currentpath[1] = 0; }
		}
		else
		{
			currentpath[0] = '/';
			currentpath[1] = 0;
		}
	}

	game_folder_total = 0;
	lfname_temp[0] = 0;
	memset(&fileinfo,00,sizeof(fileinfo));
	fileinfo.lfname = lfname_temp;
	fileinfo.lfsize  =MAX_filename_len;

	Read_all_DIR();

	if(readdir_fail)
		Show_error_info(readdir_fail, readdir_stage, (const char *)currentpath);
	
	file_select = 0;
	show_offset = 0;
relisted:
	updata = 1;
	shift = 0;

#ifdef LANG_ZH
	zh_box_forget();
#else
	DrawGB(0);
	DrawGB(3);
#endif
	
re_showfile:
	pad_take();
	while(1)
	{
		shift++;		
		if(updata)
		{
			shift = 0;
#ifndef LANG_ZH
			if(updata==4){
				hw_set_page(A000Address_SRAM);
				if(ui_font) list12_scroll(scroll_from, show_offset, file_select);
				else if(!list8_scroll(scroll_from, show_offset, file_select)) Show_filename(show_offset,file_select);
			}
			else
#else
			if(updata==4 || updata==5){
				hw_set_page(A000Address_SRAM);
				if (list_zh_show_interruptible(show_offset, file_select, 1U))
				{
					updata = 0;
					goto poll_input_now;
				}
				updata = 0;
			}
			else
#endif
			if(updata==1){
				hw_set_page(A000Address_SRAM);
				Show_filename(show_offset,file_select);
			}
			else if((updata>1) && (updata<4)){
				hw_set_page(A000Address_SRAM);
				Refresh_filename(show_offset,file_select,updata);
			}
		}
		if(keymark)
		{
			keymark = 0;
			key_t = (UINT8)sys_time;
		}
		if(game_folder_total){
			Filename_loop(shift,show_offset,file_select);
		}

		updata=0;
		wait_vbl_done();

#ifdef LANG_ZH
poll_input_now:
		raw_pad  = joypad();
		edge_pad = pad_take();
		keysrepeat = (UINT8)((edge_pad & (J_A | J_B | J_SELECT | J_START | J_LEFT | J_RIGHT)) |
		                     (raw_pad  & (J_UP | J_DOWN)));

		if (edge_pad & (J_LEFT | J_RIGHT))
		{
			lr_hold = (UINT8)(edge_pad & (J_LEFT | J_RIGHT));
			lr_t    = (UINT8)sys_time;
			lr_next = 10U;
		}
		else if (lr_hold && (raw_pad & lr_hold))
		{
			if ((UINT8)((UINT8)sys_time - lr_t) >= lr_next)
			{
				keysrepeat |= lr_hold;
				lr_t    = (UINT8)sys_time;
				lr_next = 5U;
			}
		}
		else
		{
			lr_hold = 0U;
		}

		navstep = 1U;
		if (raw_pad & (J_UP | J_DOWN))
		{
			if (!keyhold)
			{
				keyhold = 1U;
				keystage = 0U;
				keynext = 14U;
				keymark = 1U;
			}
			else if ((UINT8)((UINT8)sys_time - key_t) >= keynext)
			{
				keynext = (keystage < 6U) ? (UINT8)(5U - (keystage >> 1)) : 3U;
				if (keystage < 6U) keystage++;
				navstep = 1U;
				key_t = (UINT8)sys_time;
			}
			else keysrepeat &= (UINT8)~(J_UP | J_DOWN);
		}
		else
		{
			keyhold = 0U;
		}
#else
		keysrepeat = (UINT8)((joypad() & 0x0FU) | (pad_take() & 0xF0U));
		if(++keydiv >= KEY_DIR_DIV)
		{
			keydiv = 0;
		}
		else
		{
			keysrepeat &= (UINT8)~(J_LEFT | J_RIGHT);
		}

		navstep = 1U;
		if(keysrepeat & (J_UP | J_DOWN))
		{
			if(!keyhold)
			{
				keyhold = 1U;
				keystage = 0U;
				keynext = 18U;
				keymark = 1U;
			}
			else if((UINT8)((UINT8)sys_time - key_t) >= keynext)
			{
				keynext = (keystage < 6U) ? (UINT8)(6U - (keystage >> 1)) : 3U;
				if(keystage < 6U) keystage++;
				navstep = (UINT8)((keystage >> 1) + 1U);
				key_t = (UINT8)sys_time;
			}
			else keysrepeat &= (UINT8)~(J_UP | J_DOWN);
		}
		else
		{
			keyhold = 0;
		}
#endif

		if(pick_rom || to_set)
		{
			keysrepeat &= (UINT8)~J_START;
			if(to_set || (keysrepeat & J_SELECT) || ((keysrepeat & J_B) && (currentpath[1] == 0)))
			{
				pick_rom = 0;
				to_set = 0;
#ifdef LANG_ZH
				set_row = 4U;
				goto enter_zh_set;
#else
				page_num = 0;
				keysrepeat = J_SELECT;
#endif
			}
		}

		if(keysrepeat & J_LEFT){
	    if ( show_offset )
	    {
	      if ( show_offset > (LIST_ROWS - 1))
	        show_offset -= LIST_ROWS;
	      else
	        show_offset = 0;

#ifdef LANG_ZH
	      updata=5;
#else
	      updata=1;
#endif
	    }
	    else{
	    	if(file_select){
	    		file_select=0;
#ifdef LANG_ZH
	    		s4_set_cursor(0U);
	    		s4_update_bottom_count(1U, game_folder_total);
#else
	    		updata=1;
#endif
	   	 	}
	    }
    }
		else if(keysrepeat &  J_RIGHT){
      if ( show_offset + LIST_ROWS < game_folder_total )
      {
        if ( show_offset + (LIST_ROWS * 2) <= game_folder_total )
          show_offset += LIST_ROWS;
        else
          show_offset = game_folder_total - LIST_ROWS;

#ifdef LANG_ZH
				updata=5;
#else
				updata=1;
#endif
      }
			else if(game_folder_total && ((UINT16)(show_offset + file_select + 1) < game_folder_total))
			{
				file_select = (BYTE)(game_folder_total - show_offset - 1);
#ifdef LANG_ZH
				s4_set_cursor((UINT8)file_select);
				s4_update_bottom_count(game_folder_total, game_folder_total);
#else
				updata=1;
#endif
			}
		}
		else if(keysrepeat &  J_UP){
			if (file_select) {
				file_select--;
				updata=3;
			}
			else if (show_offset) {
				scroll_from = show_offset;
				show_offset = (show_offset > navstep) ? (UINT16)(show_offset - navstep) : 0;
				updata=4;
			}
			else if (game_folder_total > 1) {
				if (game_folder_total > LIST_ROWS) {
					show_offset = game_folder_total - LIST_ROWS;
					file_select = LIST_ROWS - 1;
					updata=4;
				}
				else {
					file_select = (BYTE)(game_folder_total - 1);
#ifdef LANG_ZH
					s4_set_cursor((UINT8)file_select);
					s4_update_bottom_count(game_folder_total, game_folder_total);
#else
					updata=1;
#endif
				}
			}
    }
		else if(keysrepeat &  J_DOWN){
			if (file_select < (LIST_ROWS - 1))
			{
				if ((UINT16)(show_offset + file_select + 1) < game_folder_total)
				{
					file_select++;
					updata=2;
				}
			}
			else if ((UINT16)(show_offset + LIST_ROWS) < game_folder_total)
			{
				scroll_from = show_offset;
				show_offset += navstep;
				if((UINT16)(show_offset + LIST_ROWS) > game_folder_total)
					show_offset = game_folder_total - LIST_ROWS;
				updata=4;
			}
			if (!updata && (game_folder_total > 1) &&
			    ((UINT16)(show_offset + file_select + 1) >= game_folder_total))
			{
				show_offset = 0;
				file_select = 0;
				updata=4;
			}
    }
#ifdef LANG_ZH
		else if(keysrepeat & J_SELECT){
			rn = Recently_Load();
			rsel = 0;
			rtop = 0;
			rshift = 0;
			list_zh_recent(rn, rsel);
			pad_take();

			while(1)
			{
				wait_vbl_done();
				if (rn)
				{
					rshift++;
					list_zh_recent_loop(rshift, rtop, rsel, rn);
				}
				rkey = pad_menu();
				if (!rkey) continue;

				if (rkey & J_SELECT)
				{
					set_row = 0U;
					goto enter_zh_set;
				}
				if (rkey & J_B)
				{
					goto relisted;
				}
				if (!rn) continue;

				if (rkey & J_UP)
				{
					UINT8 oldsel = rsel;
					rsel = rsel ? (UINT8)(rsel - 1U) : (UINT8)(rn - 1U);
					rshift = 0;
					if (rsel < rtop)
					{
						rtop = rsel;
						list_zh_recent_window(rn, rtop, rsel);
					}
					else if ((UINT8)(rsel - rtop) >= ZH_RECENT_ROWS)
					{
						rtop = (UINT8)(rn - ZH_RECENT_ROWS);
						list_zh_recent_window(rn, rtop, rsel);
					}
					else
					{
						list_zh_recent_refresh(rtop, oldsel, rsel, rn);
					}
				}
				else if (rkey & J_DOWN)
				{
					UINT8 oldsel = rsel;
					rsel = ((UINT8)(rsel + 1U) < rn) ? (UINT8)(rsel + 1U) : 0U;
					rshift = 0;
					if (rsel < rtop)
					{
						rtop = 0U;
						list_zh_recent_window(rn, rtop, rsel);
					}
					else if ((UINT8)(rsel - rtop) >= ZH_RECENT_ROWS)
					{
						rtop = (UINT8)(rsel - (ZH_RECENT_ROWS - 1U));
						list_zh_recent_window(rn, rtop, rsel);
					}
					else
					{
						list_zh_recent_refresh(rtop, oldsel, rsel, rn);
					}
				}
				else if (rkey & J_START)
				{
					HW_BANK = RECENT_sram_bank;
					hw_set_page(A000Address_SRAM);
					strncpy(lfname_temp, (char*)pFilename_buffer[rsel].filename, MAX_path_len - 1);
					lfname_temp[MAX_path_len - 1] = 0;
					rext = my_strrchr(lfname_temp, '/');
					if (rext != NULL)
					{
						save_manager(rext + 1);
						rn = Recently_Load();
						list_zh_recent(rn, rsel);
						if (rtop) list_zh_recent_window(rn, rtop, rsel);
						pad_take();
					}
				}
				else if (rkey & J_A)
				{
					HW_BANK = RECENT_sram_bank;
					hw_set_page(A000Address_SRAM);
					strncpy(lfname_temp, (char*)pFilename_buffer[rsel].filename, MAX_path_len-1);
					lfname_temp[MAX_path_len-1] = 0;

					rext = my_strrchr(lfname_temp, '/');
					if(rext == NULL) continue;
					rpathlen = (INT16)(rext - lfname_temp);
					if(rpathlen < 0 || rpathlen >= MAX_path_len) continue;

					memcpy(currentpath, lfname_temp, (UINT16)rpathlen);
					currentpath[rpathlen] = 0;
					if(rpathlen == 0) { currentpath[0]='/'; currentpath[1]=0; }

					hw_set_page(A000Address_TF);
					f_chdir(currentpath);
					memmove(lfname_temp, rext+1, strlen(rext+1)+1);

					Show_loading();
					Save_filename();
					count_play = 0U;
					goto BOOT;
				}
			}

		enter_zh_set:
			{
				UINT8 sr = s4_settings_tab(set_row);
				if (sr == 2U)
				{
					goto refind_file;
				}
				set_row = 0U;
				if (sr == 0U && game_folder_total != 0U)
				{
					goto relisted;
				}
				goto refind_file;
			}
		}
		else if(keysrepeat & J_START){
			if (game_folder_total)
			{
				BANK_num = (show_offset + file_select) / Num_perBank;
				BANK_index = (show_offset + file_select) % Num_perBank;
				hw_set_page(A000Address_SRAM);
				HW_BANK = Folder_sram_bank + BANK_num;
				if (pFilename_buffer[BANK_index].fattrib != AM_DIR)
				{
					UINT8 rm = rom_menu_ex(show_offset, file_select, 1U);
					if (rm == 2U)
					{
						list_resort(&show_offset, &file_select);
						goto relisted;
					}
					if (rm == 3U)
					{
						goto launch_selected_rom;
					}
					pad_take();
				}
			}
		}
#else
		else if(keysrepeat &  J_SELECT){
			page_num++;
			if(page_num==2){
				page_num=0;
			}
			else if(page_num==1){
				DrawGB(1);
				Set_window();
				page_num	=2;	
				if(pick_rom)
				{
					updata=1;
					goto refind_file;
				}
				if(tab_to_sd)
				{
					tab_to_sd = 0;
					updata=1;
					goto refind_file;
				}
			}
			
			if(page_num==2){//help
				DrawGB(2);
				Help_window();
				updata=1;
				delay(50);
				goto refind_file;
			}
    }
    else if(keysrepeat & J_START){
				rn = Recently_Load();
				if(rn == 0)
				{
					updata = 1;
					goto re_showfile;
				}

				rsel = 0;
				rdiv = 0;
				rshift = 0;

				DrawGB(4);
				if(ui_font)
				{
					UINT8 rt[UI_LEN(UI_RECENT_TITLE) + 1U];

					memcpy(rt, UI_RECENT_TITLE, UI_LEN(UI_RECENT_TITLE) + 1U);
					text12_center(rt, 0U);
				}
				else
				Draw_Text(UI_RECENT_TITLE, UI_LEN(UI_RECENT_TITLE), 2, 0);
				Show_gamelist_BG();
				Show_recent_list(rn, rsel);

				while(1)
				{
					wait_vbl_done();
					rshift++;
					Show_recent_scroll(rn, rsel, rshift);
					if(++rdiv >= 2)
					{
						rdiv = 0;
						rkey = joypad();
					}
					else
					{
						rkey = 0;
					}

					if(rkey & J_UP)
					{
						if(rsel) { rsel--; rshift = 0; Show_recent_list(rn, rsel); }
					}
					else if(rkey & J_DOWN)
					{
						if(rsel + 1 < rn) { rsel++; rshift = 0; Show_recent_list(rn, rsel); }
					}
					else if(rkey & J_A)
					{
						HW_BANK = Folder_sram_bank;
						strncpy(lfname_temp, (char*)pFilename_buffer[rsel].filename, MAX_path_len-1);
						lfname_temp[MAX_path_len-1] = 0;

						rext = my_strrchr(lfname_temp, '/');
						if(rext == NULL) continue;
						rpathlen = (INT16)(rext - lfname_temp);
						if(rpathlen < 0 || rpathlen >= MAX_path_len) continue;

						memcpy(currentpath, lfname_temp, (UINT16)rpathlen);
						currentpath[rpathlen] = 0;
						if(rpathlen == 0) { currentpath[0]='/'; currentpath[1]=0; }

						hw_set_page(A000Address_TF);
						f_chdir(currentpath);
						memmove(lfname_temp, rext+1, strlen(rext+1)+1);

						Show_loading();
						Save_filename();
						count_play = 0U;
						goto BOOT;
					}
					else if(rkey & J_B)
					{
						updata = 1;
						goto refind_file;
					}
				}
    }
#endif
		else if(keysrepeat &  J_A){
						if (!game_folder_total) continue;
						BANK_num = (show_offset+file_select)/Num_perBank;
						BANK_index = (show_offset+file_select)%Num_perBank;			
						hw_set_page(A000Address_SRAM);
						HW_BANK = Folder_sram_bank+BANK_num;
						if(pFilename_buffer[BANK_index].fattrib == AM_DIR)
						{
							UINT16 plen2 = strlen(currentpath);
							UINT16 flen = strlen((char*)pFilename_buffer[BANK_index].filename);
							if(plen2 + flen + 2 >= MAX_path_len)
							{
								goto refind_file;
							}
#ifdef LANG_ZH
							browser_nav_enter(pFilename_buffer[BANK_index].fsize);
							hw_set_page(A000Address_SRAM);
							HW_BANK = Folder_sram_bank+BANK_num;
#endif
							res =  mystrcmp(currentpath,s_root);
							if(res !=0){
								mystrcat_n(currentpath,s_root,MAX_path_len);
							}
							mystrcat_n(currentpath,(char*)pFilename_buffer[BANK_index].filename,MAX_path_len);
							goto refind_file;
						}
			      
						else{   //  file
							if(pick_rom)
							{
								const UINT8 *nm = pFilename_buffer[BANK_index].filename;
								UINT8 n = (UINT8)strlen((const char *)nm);

								if(!(((n > 3U) && (nm[n - 3U] == '.') && ((nm[n - 2U] | 0x20U) == 'g') && ((nm[n - 1U] | 0x20U) == 'b')) ||
								     ((n > 4U) && (nm[n - 4U] == '.') && ((nm[n - 3U] | 0x20U) == 'g') && ((nm[n - 2U] | 0x20U) == 'b') &&
								      ((nm[n - 1U] | 0x20U) == 'c'))))
									continue;
								strcpy(lfname_temp, (const char *)nm);
								cfg_flaunch_pick(lfname_temp);
								to_set = 1;
								continue;
							}
							{
								UINT8 rm = rom_menu(show_offset, file_select);
								if(rm == 2U)
								{
									list_resort(&show_offset, &file_select);
									goto relisted;
								}
								if(rm)
								{
									pad_take();
									continue;
								}
							}
#ifdef LANG_ZH
						launch_selected_rom:
							BANK_num = (show_offset+file_select)/Num_perBank;
							BANK_index = (show_offset+file_select)%Num_perBank;
							hw_set_page(A000Address_SRAM);
							HW_BANK = Folder_sram_bank+BANK_num;
#endif
							Show_loading();
	
							mem_set(lfname_temp,0x00,MAX_path_len);
							strcpy(lfname_temp,pFilename_buffer[BANK_index].filename);
			      								
							pext=my_strrchr(lfname_temp, '.');
							if((pext == NULL) || ((UINT16)(pext - lfname_temp) + 5 > MAX_path_len))
							{
								Show_Error_file();
								while(joypad() != J_B) delay(50);
								goto refind_file;
							}
							mem_set(currentpath_temp,0x00,6);
							memcpy(currentpath_temp,pext,5);
							if(XIAOXIE(currentpath_temp[1])) currentpath_temp[1] = ZHUANDAXIE(currentpath_temp[1]);
							if(XIAOXIE(currentpath_temp[2])) currentpath_temp[2] = ZHUANDAXIE(currentpath_temp[2]);
							if(XIAOXIE(currentpath_temp[3])) currentpath_temp[3] = ZHUANDAXIE(currentpath_temp[3]);

							if( mem_cmp(currentpath_temp,".GBC",5) )
							{			
								if( mem_cmp(currentpath_temp,".GB",4) )
								{
									Show_Error_file();
									while(1)
									{
										keysrepeat = joypad();
										if(keysrepeat &  J_B) break;
									}
									goto refind_file;	
								}							
							}
							Save_filename();
							count_play = 1U;
								
							BOOT:
							cfg_launch(count_play);
							res = GatherMetadata(lfname_temp);
							if(res == 0xFF){
								Show_Error_file();
								while(joypad() != J_B) delay(50);
								goto refind_file;
							}							
							
							{
								if(m_bBattery){
									Show_LOAD_info(0);
									if(LoadSAVE2SRAM(lfname_temp,0x2000) == 0)
										Show_LOAD_info(1);
									else
										Show_LOAD_info(2);
								}	

								if(Check_game_save_FAT(lfname_temp) != 0) goto refind_file;
								hw_set_page(A000Address_FATbuffer);
															
								SetTypesControl((m_bRTCPresent<<7) |m_Type);
								Set_GBboy(0x11);

								SetRAMBankCount(m_iRAMSize);
								SetROMBankCount(m_iROMSize );
								SetROMHeader_Checksum();

#ifdef LANG_ZH
								s4_prepare_launch();
#else
								DISPLAY_OFF;
								disable_interrupts();
#endif
								Send_FATbuffer(SD_buffer);

								while(1);							
							}
							break;							
						}
				}
		else if(keysrepeat &  J_B){
		   			if(mystrcmp(currentpath,s_root) !=0 ){		
			    		memcpy(currentpath_temp,currentpath,MAX_path_len);
			    		{
			    			TCHAR *p=my_strrchr(currentpath_temp, '/');
			    			plen = (UINT16)(p - currentpath_temp);
			    			memcpy(currentpath, currentpath_temp, plen);
			    			currentpath[plen] = 0;
			    		}
			    		if(currentpath[0]==0) { currentpath[0]='/'; currentpath[1]=0; }
#ifdef LANG_ZH
			    		browser_nav_up();
#endif
					    goto refind_file;
				    }
    }
    
#ifndef LANG_ZH
		if(!keyhold) wait_vbl_done();
#endif
	}
}
