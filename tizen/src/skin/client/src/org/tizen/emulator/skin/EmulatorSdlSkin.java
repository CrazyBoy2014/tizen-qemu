/**
 * Emulator Skin Process
 *
 * Copyright (C) 2011 - 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

package org.tizen.emulator.skin;

import java.lang.reflect.Field;
import java.util.logging.Level;
import java.util.logging.Logger;

import org.eclipse.swt.SWT;
import org.eclipse.swt.events.MouseEvent;
import org.eclipse.swt.graphics.PaletteData;
import org.tizen.emulator.skin.comm.ICommunicator.MouseButtonType;
import org.tizen.emulator.skin.comm.ICommunicator.MouseEventType;
import org.tizen.emulator.skin.comm.ICommunicator.SendCommand;
import org.tizen.emulator.skin.comm.sock.data.DisplayStateData;
import org.tizen.emulator.skin.comm.sock.data.MouseEventData;
import org.tizen.emulator.skin.comm.sock.data.StartData;
import org.tizen.emulator.skin.config.EmulatorConfig;
import org.tizen.emulator.skin.config.EmulatorConfig.ArgsConstants;
import org.tizen.emulator.skin.dbi.OptionType;
import org.tizen.emulator.skin.exception.ScreenShotException;
import org.tizen.emulator.skin.image.ImageRegistry.IconName;
import org.tizen.emulator.skin.info.SkinInformation;
import org.tizen.emulator.skin.log.SkinLogger;
import org.tizen.emulator.skin.screenshot.SdlScreenShotWindow;
import org.tizen.emulator.skin.util.SkinUtil;
import org.tizen.emulator.skin.util.SwtUtil;

public class EmulatorSdlSkin extends EmulatorSkin {
	public static final int DISPLAY_COLOR_DEPTH = 32;

	private Logger logger = SkinLogger.getSkinLogger(
			EmulatorSdlSkin.class).getLogger();

	private PaletteData palette;

	/* touch values */
	protected static int pressingX = -1, pressingY = -1;
	protected static int pressingOriginX = -1, pressingOriginY = -1;

	private EmulatorFingers fingers;
	private int multiTouchKey;
	private int multiTouchKeySub1;
	private int multiTouchKeySub2;

	/**
	 *  Constructor
	 */
	public EmulatorSdlSkin(EmulatorConfig config,
			SkinInformation skinInfo, boolean isOnTop) {
		super(config, skinInfo, SWT.EMBEDDED, isOnTop);

		/* BGRA */
		this.palette = new PaletteData(0x0000FF00, 0x00FF0000, 0xFF000000);
	}

	@Override
	protected void skinFinalize() {
		/* remove multi-touch points */
		if (fingers != null) {
			fingers.cleanupMultiTouchState();
		}

		super.skinFinalize();
	}

	@Override
	public StartData initSkin() {
		initLayout();

		/* multi-touch toggle key */
		multiTouchKey = SWT.CTRL;
		multiTouchKeySub1 = SWT.SHIFT;
		multiTouchKeySub2 = SWT.ALT;

		fingers = new EmulatorFingers(this, palette,
				config.getArgInt(ArgsConstants.INPUT_TOUCH_MAXPOINT));

		/* maru_sdl uses this handle ID */
		long id = getDisplayHandleId();

		/* generate a start data */
		int width = getEmulatorSkinState().getCurrentResolutionWidth();
		int height = getEmulatorSkinState().getCurrentResolutionHeight();
		int scale = getEmulatorSkinState().getCurrentScale();
		short rotation = getEmulatorSkinState().getCurrentRotationId();

		boolean isBlankGuide = true;
		OptionType option = config.getDbiContents().getOption();
		if (option != null) {
			isBlankGuide = (option.getBlankGuide() == null) ?
					true : option.getBlankGuide().isVisible();
		}

		StartData startData = new StartData(id,
				width, height, scale, rotation, isBlankGuide);
		logger.info("" + startData);

		return startData;
	}

	private long getDisplayHandleId() {
		long windowHandleId = 0;

		/* org.eclipse.swt.widgets.Widget */
		if (SwtUtil.isLinuxPlatform()) {
			try {
				Field field = displayCanvas.getClass().getField("embeddedHandle");
				windowHandleId = field.getLong(displayCanvas);
				logger.info("displayCanvas.embeddedHandle:" + windowHandleId);
			} catch (IllegalArgumentException e) {
				logger.log(Level.SEVERE, e.getMessage(), e);
				shutdown();
			} catch (IllegalAccessException e ) {
				logger.log(Level.SEVERE, e.getMessage(), e);
				shutdown();
			} catch (SecurityException e ) {
				logger.log(Level.SEVERE, e.getMessage(), e);
				shutdown();
			} catch (NoSuchFieldException e) {
				logger.log(Level.SEVERE, e.getMessage(), e);
				shutdown();
			}
		} else if (SwtUtil.isWindowsPlatform()) {
			try {
				Field field = displayCanvas.getClass().getField("handle");
				windowHandleId = field.getLong(displayCanvas);
				logger.info("displayCanvas.handle:" + windowHandleId);
			} catch (IllegalArgumentException e) {
				logger.log(Level.SEVERE, e.getMessage(), e);
				shutdown();
			} catch (IllegalAccessException e) {
				logger.log(Level.SEVERE, e.getMessage(), e);
				shutdown();
			} catch (SecurityException e) {
				logger.log(Level.SEVERE, e.getMessage(), e);
				shutdown();
			} catch (NoSuchFieldException e) {
				logger.log(Level.SEVERE, e.getMessage(), e);
				shutdown();
			}
		} else {
			/* not supported */
			logger.severe("Not Supported OS platform:" + SWT.getPlatform());
			shutdown();
		}

		return windowHandleId;
	}

	@Override
	public void updateDisplay() {
		logger.info("update display");

		DisplayStateData stateData = new DisplayStateData(
				currentState.getCurrentScale(),
				currentState.getCurrentRotationId());
		communicator.sendToQEMU(SendCommand.SEND_DISPLAY_STATE,
				stateData, false);
	}

	@Override
	public void displayOn() {
		super.displayOn();
	}

	@Override
	public void displayOff() {
		super.displayOff();
	}

	/* mouse event */
	@Override
	protected void mouseMoveDelivery(MouseEvent e, int eventType) {
		int[] geometry = SkinUtil.convertMouseGeometry(e.x, e.y,
				currentState.getCurrentResolutionWidth(),
				currentState.getCurrentResolutionHeight(),
				currentState.getCurrentScale(),
				currentState.getCurrentRotationId());

		/* filtering for multi-touch */
		if (fingers.getMultiTouchEnable() == 1) {
			/* Ctrl or Shift */
			fingers.maruFingerProcessing1(eventType,
					e.x, e.y, geometry[0], geometry[1]);
			return;
		} else if (fingers.getMultiTouchEnable() == 2) {
			/* Ctrl + Shift */
			fingers.maruFingerProcessing2(eventType,
					e.x, e.y, geometry[0], geometry[1]);
			return;
		} else if (fingers.getMultiTouchEnable() == 3) {
			/* Ctrl + Alt */
			fingers.maruFingerProcessing3(eventType,
					e.x, e.y, geometry[0], geometry[1]);
			return;
		}

		MouseEventData mouseEventData = new MouseEventData(
				MouseButtonType.LEFT.value(), eventType,
				e.x, e.y, geometry[0], geometry[1], 0);

		communicator.sendToQEMU(
				SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
	}

	@Override
	protected void mouseUpDelivery(MouseEvent e) {
		int[] geometry = SkinUtil.convertMouseGeometry(e.x, e.y,
				currentState.getCurrentResolutionWidth(),
				currentState.getCurrentResolutionHeight(),
				currentState.getCurrentScale(),
				currentState.getCurrentRotationId());
		logger.info("mouseUp in display" +
				" x:" + geometry[0] + " y:" + geometry[1]);

		pressingX = pressingY = -1;
		pressingOriginX = pressingOriginY = -1;

		/* filtering for multi-touch */
		if (fingers.getMultiTouchEnable() == 1) {
			fingers.maruFingerProcessing1(MouseEventType.RELEASE.value(),
					e.x, e.y, geometry[0], geometry[1]);
			return;
		} else if (fingers.getMultiTouchEnable() == 2) {
			fingers.maruFingerProcessing2(MouseEventType.RELEASE.value(),
					e.x, e.y, geometry[0], geometry[1]);
			return;
		} else if (fingers.getMultiTouchEnable() == 3) {
			fingers.maruFingerProcessing3(MouseEventType.RELEASE.value(),
					e.x, e.y, geometry[0], geometry[1]);
			return;
		}

		MouseEventData mouseEventData = new MouseEventData(
				MouseButtonType.LEFT.value(), MouseEventType.RELEASE.value(),
				e.x, e.y, geometry[0], geometry[1], 0);

		communicator.sendToQEMU(
				SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
	}

	@Override
	protected void mouseDownDelivery(MouseEvent e) {
		int[] geometry = SkinUtil.convertMouseGeometry(e.x, e.y,
				currentState.getCurrentResolutionWidth(),
				currentState.getCurrentResolutionHeight(),
				currentState.getCurrentScale(),
				currentState.getCurrentRotationId());
		logger.info("mouseDown in display" +
				" x:" + geometry[0] + " y:" + geometry[1]);

		pressingX = geometry[0];
		pressingY = geometry[1];
		pressingOriginX = e.x;
		pressingOriginY = e.y;

		/* filtering for multi-touch */
		if (fingers.getMultiTouchEnable() == 1) {
			fingers.maruFingerProcessing1(MouseEventType.PRESS.value(),
					e.x, e.y, geometry[0], geometry[1]);
			return;
		} else if (fingers.getMultiTouchEnable() == 2) {
			fingers.maruFingerProcessing2(MouseEventType.PRESS.value(),
					e.x, e.y, geometry[0], geometry[1]);
			return;
		} else if (fingers.getMultiTouchEnable() == 3) {
			fingers.maruFingerProcessing3(MouseEventType.PRESS.value(),
					e.x, e.y, geometry[0], geometry[1]);
			return;
		}

		MouseEventData mouseEventData = new MouseEventData(
				MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
				e.x, e.y, geometry[0], geometry[1], 0);

		communicator.sendToQEMU(
				SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
	}

	/* keyboard event */
	@Override
	protected void keyReleasedDelivery(int keyCode,
			int stateMask, int keyLocation, boolean remove) {
		if (fingers.getMaxTouchPoint() > 1) {
			/* multi-touch checking */
			final int tempStateMask = stateMask & ~SWT.BUTTON1;

			if (keyCode == multiTouchKey || keyCode == multiTouchKeySub1) {
				if (tempStateMask == (multiTouchKeySub1 | multiTouchKey)) {
					fingers.setMultiTouchEnable(1);
					logger.info("enable multi-touch mode 2->1");
				} else {
					fingers.clearFingerSlot(false);
					logger.info("disable multi-touch");
				}
			} else if (keyCode == multiTouchKeySub2) {
				if (tempStateMask == (multiTouchKey | multiTouchKeySub2)) {
					fingers.setMultiTouchEnable(1);
					logger.info("enable multi-touch mode 3->1");
				} else {
					fingers.clearFingerSlot(false);
					logger.info("disable multi-touch");
				}
			}
		}

		super.keyReleasedDelivery(keyCode, stateMask, keyLocation, remove);
	}

	@Override
	protected void keyPressedDelivery(int keyCode,
			int stateMask, int keyLocation, boolean add) {
		if (fingers.getMaxTouchPoint() > 1) {
		    /* multi-touch checking */
			final int tempStateMask = stateMask & ~SWT.BUTTON1;

			if ((keyCode == multiTouchKey && tempStateMask == multiTouchKeySub2) ||
					(keyCode == multiTouchKeySub2 && tempStateMask == multiTouchKey))
			{
				/* multi-touch mode 3 supports up to 2 fingers */
				int i = fingers.getFingerCnt();
				for ( ; i > 2; i--) {
					fingers.removeFingerPointFromSlot(i - 1);
				}

				fingers.setMultiTouchEnable(3);

				logger.info("enable multi-touch mode 3");
			}
			else if ((keyCode == multiTouchKey && tempStateMask == multiTouchKeySub1) ||
					(keyCode == multiTouchKeySub1 && tempStateMask == multiTouchKey))
			{
				fingers.setMultiTouchEnable(2);

				logger.info("enable multi-touch mode 2");
			} else if (keyCode == multiTouchKeySub1 || keyCode == multiTouchKey) {
				fingers.setMultiTouchEnable(1);

				logger.info("enable multi-touch mode 1");
			} else {
				if (fingers.getMultiTouchEnable() != 0) {
					fingers.clearFingerSlot(false);
					logger.info("disable multi-touch");
				}
			}
		}

		super.keyPressedDelivery(keyCode, stateMask, keyLocation, add);
	}

	@Override
	protected void openScreenShotWindow() {
		if (screenShotDialog != null) {
			logger.info("screenshot window was already opened");
			return;
		}

		screenShotDialog = new SdlScreenShotWindow(this, config,
				palette, imageRegistry.getIcon(IconName.SCREENSHOT));

		try {
			screenShotDialog.open();
		} catch (ScreenShotException ex) {
			screenShotDialog = null;
			logger.log(Level.SEVERE, ex.getMessage(), ex);

			SkinUtil.openMessage(shell, null,
					"Fail to create a screen shot.", SWT.ICON_ERROR, config);
		} catch (Exception ex) {
			screenShotDialog = null;
			logger.log(Level.SEVERE, ex.getMessage(), ex);

			SkinUtil.openMessage(shell, null, "ScreenShot is not ready.\n" +
					"Please wait until the emulator is completely boot up.",
					SWT.ICON_WARNING, config);
		}
	}
}
