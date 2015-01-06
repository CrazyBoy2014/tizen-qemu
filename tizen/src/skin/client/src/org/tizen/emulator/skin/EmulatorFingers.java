/**
 * Multi-touch
 *
 * Copyright (C) 2011 - 2013 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Munkyu Im <munkyu.im@samsung.com>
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

import java.util.ArrayList;
import java.util.logging.Logger;

import org.eclipse.swt.graphics.Color;
import org.eclipse.swt.graphics.GC;
import org.eclipse.swt.graphics.Image;
import org.eclipse.swt.graphics.ImageData;
import org.eclipse.swt.graphics.PaletteData;
import org.eclipse.swt.graphics.Region;
import org.tizen.emulator.skin.comm.ICommunicator.MouseButtonType;
import org.tizen.emulator.skin.comm.ICommunicator.MouseEventType;
import org.tizen.emulator.skin.comm.ICommunicator.SendCommand;
import org.tizen.emulator.skin.comm.sock.SocketCommunicator;
import org.tizen.emulator.skin.comm.sock.data.MouseEventData;
import org.tizen.emulator.skin.info.EmulatorSkinState;
import org.tizen.emulator.skin.layout.rotation.SkinRotations;
import org.tizen.emulator.skin.log.SkinLogger;

public class EmulatorFingers {
	private static final int MAX_FINGER_CNT = 10;
	private static final int FINGER_POINT_SIZE = 32;
	private static final int FINGER_POINT_ALPHA = 0x7E;

	private Logger logger =
			SkinLogger.getSkinLogger(EmulatorFingers.class).getLogger();

	private EmulatorSkin skin;
	protected SocketCommunicator communicator;
	private EmulatorSkinState currentState;

	private int multiTouchEnable;
	private int maxTouchPoint;
	protected int fingerCnt;

	private int grabFingerID = 0;
	private ArrayList<FingerPoint> FingerPointList;

	protected int fingerPointSize;
	protected int fingerPointSizeHalf;
	protected Image fingerPointImage;

	/**
	 *  Constructor
	 */
	EmulatorFingers(EmulatorSkin skin, PaletteData palette, int maximum) {
		this.skin = skin;
		this.currentState = skin.currentState;
		this.communicator = skin.communicator;
		this.fingerPointImage = null;

		initMultiTouchState(maximum, palette);
	}

	/* a finger */
	static class FingerPoint {
		private int id;
		private int originX; /* host position */
		private int originY;
		private int x; /* guest position */
		private int y;

		FingerPoint(int originX, int originY, int x, int y) {
			this.originX = originX;
			this.originY = originY;
			this.x = x;
			this.y = y;
		}

		FingerPoint(int id, int originX, int originY, int x, int y) {
			this.id = id;
			this.originX = originX;
			this.originY = originY;
			this.x = x;
			this.y = y;
		}
	};

	public int removeFingerPointFromSlot(int index) {
		grabFingerID = 0;

		FingerPoint finger = getFingerPointFromSlot(index);
		if (finger != null) {
			logger.info("id " + finger.id + " finger releasing");

			if (finger.id > 0) {
				MouseEventData mouseEventData = new MouseEventData(
						MouseButtonType.LEFT.value(), MouseEventType.RELEASE.value(),
						0, 0, finger.x, finger.y, finger.id - 1);
				communicator.sendToQEMU(
						SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
			}

			finger.id = 0;
			finger.originX = finger.originY = finger.x = finger.y = -1;

			fingerCnt--;
		}

		return fingerCnt;
	}

	public FingerPoint getFingerPointFromSlot(int index) {
		if (index < 0 || index >= getMaxTouchPoint()) {
			return null;
		}

		return FingerPointList.get(index);
	}

	public FingerPoint getFingerPointSearch(int x, int y) {
		FingerPoint finger = null;
		int fingerArea = fingerPointSizeHalf + 2 +
				((100 - skin.currentState.getCurrentScale()) * 4 / 100);

		for (int i = fingerCnt - 1; i >= 0; i--) {
			finger = getFingerPointFromSlot(i);

			if (finger != null) {
				if (x >= (finger.x - fingerArea) &&
						x < (finger.x + fingerArea) &&
						y >= (finger.y - fingerArea) &&
						y < (finger.y + fingerArea)) {
					return finger;
				}
			}
		}

		return null;
	}

	private void initMultiTouchState(int maximum, PaletteData palette) {
		multiTouchEnable = 0;

		int fingerCntMax = maximum;
		if (fingerCntMax > MAX_FINGER_CNT) {
			fingerCntMax = MAX_FINGER_CNT;
		}
		setMaxTouchPoint(fingerCntMax);

		logger.info("maxTouchPoint : " + getMaxTouchPoint());
		fingerCnt = 0;

		FingerPointList = new ArrayList<FingerPoint>();
		for (int i = 0; i < getMaxTouchPoint(); i++) {
			FingerPointList.add(new FingerPoint(-1, -1, -1, -1));
		}

		fingerPointSize = FINGER_POINT_SIZE;
		fingerPointSizeHalf = fingerPointSize / 2;

		if (palette != null) {
			Color pointOutlineColor = new Color(skin.getShell().getDisplay(),
					0xDD, 0xDD, 0xDD);
			Color pointColor = new Color(skin.getShell().getDisplay(),
					0x0F, 0x0F, 0x0F);

			ImageData imageData = new ImageData(
					fingerPointSize + 4, fingerPointSize + 4, 32, palette);
			imageData.transparentPixel = 0;
			fingerPointImage = new Image(skin.getShell().getDisplay(), imageData);

			/* draw point image */
			GC gc = new GC(fingerPointImage);

			gc.setBackground(pointColor);
			gc.fillOval(2, 2, fingerPointSize, fingerPointSize);
			gc.setForeground(pointOutlineColor);
			gc.drawOval(0, 0, fingerPointSize + 2, fingerPointSize + 2);

			gc.dispose();
			pointOutlineColor.dispose();
			pointColor.dispose();
		}
	}

	public void setMultiTouchEnable(int mode) {
		multiTouchEnable = mode;
	}

	public int getMultiTouchEnable() {
		return multiTouchEnable;
	}

	public int getFingerCnt() {
		return fingerCnt;
	}

	protected int addFingerPoint(int originX, int originY, int x, int y) {
		if (fingerCnt == getMaxTouchPoint()) {
			logger.warning("support multi-touch up to "
					+ getMaxTouchPoint() + " fingers");
			return -1;
		}

		fingerCnt += 1;

		FingerPointList.get(fingerCnt - 1).id = fingerCnt;
		FingerPointList.get(fingerCnt - 1).originX = originX;
		FingerPointList.get(fingerCnt - 1).originY = originY;
		FingerPointList.get(fingerCnt - 1).x = x;
		FingerPointList.get(fingerCnt - 1).y = y;

		logger.info("id " + fingerCnt + " finger touching");

		return fingerCnt;
	}

	protected void drawFingerPoints(GC gc) {
		int alpha = gc.getAlpha();
		gc.setAlpha(FINGER_POINT_ALPHA);

		FingerPoint fingerSlot = null;
		for (int i = 0; i < fingerCnt; i++) {
			fingerSlot = getFingerPointFromSlot(i);

			if (fingerSlot != null) {
				gc.drawImage(fingerPointImage,
						fingerSlot.originX - fingerPointSizeHalf - 2,
						fingerSlot.originY - fingerPointSizeHalf - 2);
			}
		}

		gc.setAlpha(alpha);
	}

	public void maruFingerProcessing1(
			int touchType, int originX, int originY, int x, int y) {
		FingerPoint finger = null;
		MouseEventData mouseEventData = null;

		if (touchType == MouseEventType.PRESS.value() ||
				touchType == MouseEventType.DRAG.value()) { /* pressed */
			if (grabFingerID > 0) {
				finger = getFingerPointFromSlot(grabFingerID - 1);
				if (finger != null) {
					finger.originX = originX;
					finger.originY = originY;
					finger.x = x;
					finger.y = y;

					if (finger.id != 0) {
						/* logger.info("id " + grabFingerID +
								" finger multi-touch dragging : (" + x + ", " + y + ")"); */

						mouseEventData = new MouseEventData(
								MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
								originX, originY, x, y, grabFingerID - 1);
						communicator.sendToQEMU(
								SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
					} 
				}

				return;
			}

			if (fingerCnt == 0)
			{ /* first finger touch input */
				logger.info("multi-touch mode 1 processing");

				if (addFingerPoint(originX, originY, x, y) == -1) {
					return;
				}

				mouseEventData = new MouseEventData(
						MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
						originX, originY, x, y, 0);
				communicator.sendToQEMU(
						SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
			}
			else if ((finger = getFingerPointSearch(x, y)) != null)
			{ /* check the position of previous touch event */
				/* finger point is selected */
				grabFingerID = finger.id;
				logger.info("id " + grabFingerID + " finger is grabbed");
			}
			else if (fingerCnt == getMaxTouchPoint())
			{ /* Let's assume that this event is last finger touch input */
				finger = getFingerPointFromSlot(fingerCnt - 1);
				if (finger != null) {
					/* send release event */
	        		mouseEventData = new MouseEventData(
							MouseButtonType.LEFT.value(), MouseEventType.RELEASE.value(),
							originX, originY, finger.x, finger.y, fingerCnt - 1);
					communicator.sendToQEMU(
							SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);

					/* update position */
					finger.originX = originX;
					finger.originY = originY;
					finger.x = x;
					finger.y = y;

					if (finger.id != 0) {
						logger.info("id " + finger.id + " finger touching");
						mouseEventData = new MouseEventData(
								MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
								originX, originY, x, y, fingerCnt - 1);
						communicator.sendToQEMU(
								SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
					}
				}
			}
			else /* one more finger */
			{
				if (addFingerPoint(originX, originY, x, y) == -1) {
					return;
				}

				mouseEventData = new MouseEventData(
						MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
						originX, originY, x, y, fingerCnt - 1);
				communicator.sendToQEMU(
						SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
			}

		} else if (touchType == MouseEventType.RELEASE.value()) { /* released */
			//logger.info("mouse up for multi touch");
			grabFingerID = 0;
		}
	}

	public void maruFingerProcessing2(
			int touchType, int originX, int originY, int x, int y) {
		FingerPoint finger = null;
		MouseEventData mouseEventData = null;

		if (touchType == MouseEventType.PRESS.value() ||
				touchType == MouseEventType.DRAG.value()) { /* pressed */
			if (grabFingerID > 0) {
				finger = getFingerPointFromSlot(grabFingerID - 1);
				if (finger != null) {
					final int originDistanceX = originX - finger.originX;
					final int originDistanceY = originY - finger.originY;
					final int distanceX = x - finger.x;
					final int distanceY = y - finger.y;

					int i = 0;

					/* bounds checking */
					Region maskRegion = skin.getDisplayCanvas().getRegion();
					if (maskRegion == null) {
						final int currrntScreenW = currentState.getCurrentResolutionWidth();
						final int currrntScreenH = currentState.getCurrentResolutionHeight();

						for (i = 0; i < fingerCnt; i++) {
							finger = getFingerPointFromSlot(i);
							if (finger != null) {
								if (finger.x + distanceX >= currrntScreenW ||
										finger.x + distanceX < 0 ||
										finger.y + distanceY >= currrntScreenH ||
										finger.y + distanceY < 0) {
									logger.info("id " + (i + 1) + " finger is out of bounds : (" +
											(finger.x + distanceX) + ", " +
											(finger.y + distanceY) + ")");
									/* do nothing */
									return;
								}
							}
						}
					} else {
						for (i = 0; i < fingerCnt; i++) {
							finger = getFingerPointFromSlot(i);
							if (finger != null) {
								if (maskRegion.contains(finger.originX + originDistanceX,
										finger.originY + originDistanceY) == false) {
									logger.info("id " + (i + 1) + " finger is out of bounds : (" +
											(finger.originX + originDistanceX) + ", " +
											(finger.originY + originDistanceY) + ")");
									/* do nothing */
									return;
								}
							}
						}
					}

					/* move */
					for (i = 0; i < fingerCnt; i++) {
						finger = getFingerPointFromSlot(i);
						if (finger != null) {
							finger.originX += originDistanceX;
							finger.originY += originDistanceY;
							finger.x += distanceX;
							finger.y += distanceY;

							if (finger.id != 0) {
								mouseEventData = new MouseEventData(
										MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
										finger.originX, finger.originY, finger.x, finger.y, i);
								communicator.sendToQEMU(
										SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);

								/* logger.info(String.format(
										"id %d finger multi-touch dragging = (%d, %d)",
										i + 1, finger.x, finger.y)); */
							}

							try {
								Thread.sleep(1);
							} catch (InterruptedException e) {
								e.printStackTrace();
							}
						}
					}
				}

				return;
			}

			if (fingerCnt == 0)
			{ /* first finger touch input */
				logger.info("multi-touch mode 2 processing");

				if (addFingerPoint(originX, originY, x, y) == -1) {
					return;
				}

				mouseEventData = new MouseEventData(
						MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
						originX, originY, x, y, 0);
				communicator.sendToQEMU(
						SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
			}
			else if ((finger = getFingerPointSearch(x, y)) != null)
			{ /* check the position of previous touch event */
				/* finger point is selected */
				grabFingerID = finger.id;
				logger.info("id " + grabFingerID + " finger is grabbed");
			}
			else if (fingerCnt == getMaxTouchPoint())
			{
				/* do nothing */
				return;
			}
			else /* one more finger */
			{
				if (addFingerPoint(originX, originY, x, y) == -1) {
					return;
				}

				mouseEventData = new MouseEventData(
						MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
						originX, originY, x, y, fingerCnt - 1);
				communicator.sendToQEMU(
						SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
			}

		} else if (touchType == MouseEventType.RELEASE.value()) { /* released */
			//logger.info("mouse up for multi touch");
			grabFingerID = 0;
		}
	}

	public void maruFingerProcessing3(
			int touchType, int originX, int originY, int x, int y) {
		FingerPoint finger = null;
		MouseEventData mouseEventData = null;

		if (touchType == MouseEventType.PRESS.value() ||
				touchType == MouseEventType.DRAG.value()) { /* pressed */
			if (grabFingerID > 0) {
				finger = getFingerPointFromSlot(grabFingerID - 1);
				if (finger != null) {
					final int originDistanceX = originX - finger.originX;
					final int originDistanceY = originY - finger.originY;
					final int distanceX = x - finger.x;
					final int distanceY = y - finger.y;

					/* move */
					finger.originX += originDistanceX;
					finger.originY += originDistanceY;
					finger.x += distanceX;
					finger.y += distanceY;
					if (finger.id != 0) {
						mouseEventData = new MouseEventData(
								MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
								finger.originX, finger.originY, finger.x, finger.y, finger.id - 1);
						communicator.sendToQEMU(
								SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);

						/* logger.info(String.format(
								"id %d finger multi-touch dragging = (%d, %d)",
								i + 1, finger.x, finger.y)); */
					}

					if (fingerCnt > 1) {
						FingerPoint coFinger = getFingerPointFromSlot(
								(grabFingerID == 2) ? 0 : 1);
						if (coFinger != null) {
							/* bounds checking */
							Region maskRegion = skin.getDisplayCanvas().getRegion();
							if (maskRegion == null) {
								final int currrntScreenW = currentState.getCurrentResolutionWidth();
								final int currrntScreenH = currentState.getCurrentResolutionHeight();

								if (coFinger.x - distanceX >= currrntScreenW ||
										coFinger.x - distanceX < 0 ||
										coFinger.y - distanceY >= currrntScreenH ||
										coFinger.y - distanceY < 0) {
									logger.info("id " + coFinger.id + " finger is out of bounds : (" +
											(coFinger.x - distanceX) + ", " +
											(coFinger.y - distanceY) + ")");
									/* do nothing */
									return;
								}
							} else {
								if (maskRegion.contains(coFinger.originX - originDistanceX,
										coFinger.originY - originDistanceY) == false) {
									logger.info("id " + coFinger.id + " finger is out of bounds : (" +
											(coFinger.originX - originDistanceX) + ", " +
											(coFinger.originY - originDistanceY) + ")");
									/* do nothing */
									return;
								}
							}

							/* move */
							coFinger.originX -= originDistanceX;
							coFinger.originY -= originDistanceY;
							coFinger.x -= distanceX;
							coFinger.y -= distanceY;
							if (coFinger.id != 0) {
								mouseEventData = new MouseEventData(
										MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
										coFinger.originX, coFinger.originY,
										coFinger.x, coFinger.y, coFinger.id - 1);
								communicator.sendToQEMU(
										SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
							}
						}
					}
				}

				return;
			}

			if (fingerCnt == 0)
			{ /* first finger touch input */
				logger.info("multi-touch mode 3 processing");

				if (addFingerPoint(originX, originY, x, y) == -1) {
					return;
				}

				mouseEventData = new MouseEventData(
						MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
						originX, originY, x, y, 0);
				communicator.sendToQEMU(
						SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
			}
			else if ((finger = getFingerPointSearch(x, y)) != null)
			{ /* check the position of previous touch event */
				/* finger point is selected */
				grabFingerID = finger.id;
				logger.info("id " + grabFingerID + " finger is grabbed");
			}
			else if (fingerCnt >= 2) /* supports up to 2 fingers */
			{ /* Let's assume that this event is last finger touch input */
				finger = getFingerPointFromSlot(1);
				if (finger != null) {
					/* send release event */
					mouseEventData = new MouseEventData(
							MouseButtonType.LEFT.value(), MouseEventType.RELEASE.value(),
							originX, originY, finger.x, finger.y, 1);
					communicator.sendToQEMU(
							SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);

					/* update position */
					finger.originX = originX;
					finger.originY = originY;
					finger.x = x;
					finger.y = y;

					if (finger.id != 0) {
						logger.info("id " + finger.id + " finger touching");
						mouseEventData = new MouseEventData(
								MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
								originX, originY, x, y, 1);
						communicator.sendToQEMU(
								SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
					}
				}
			}
			else /* one more finger */
			{
				if (addFingerPoint(originX, originY, x, y) == -1) {
					return;
				}

				mouseEventData = new MouseEventData(
						MouseButtonType.LEFT.value(), MouseEventType.PRESS.value(),
						originX, originY, x, y, fingerCnt - 1);
				communicator.sendToQEMU(
						SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
			}

		} else if (touchType == MouseEventType.RELEASE.value()) { /* released */
			if (grabFingerID != 0) {
				logger.info("id " + grabFingerID + " finger releasing");
			}
			grabFingerID = 0;
		}
	}

	private Boolean calculateOriginCoordinates(
			int scaledDisplayWitdh, int scaledDisplayHeight,
			double scaleFactor, short rotationId, FingerPoint finger) {
		int pointX = 0, pointY = 0;
		int rotatedPointX = 0, rotatedPointY = 0;
		int flag = 0;

		/* logger.info("ScaledLcdWitdh:" + ScaledLcdWitdh +
				" ScaledLcdHeight:" + ScaledLcdHeight +
				" scaleFactor:" + scaleFactor + " rotationType:" + rotationType); */

		rotatedPointX = pointX = (int)(finger.x * scaleFactor);
		rotatedPointY = pointY = (int)(finger.y * scaleFactor);

		/* logger.info("rotatedPointX:" + rotatedPointX +
				" rotatedPointY:" + rotatedPointY); */

		if (rotationId == SkinRotations.LANDSCAPE_ID) {
			rotatedPointX = pointY;
			rotatedPointY = scaledDisplayWitdh - pointX;
		} else if (rotationId == SkinRotations.REVERSE_PORTRAIT_ID) {
			rotatedPointX = scaledDisplayWitdh - pointX;
			rotatedPointY = scaledDisplayHeight - pointY;
		} else if (rotationId == SkinRotations.REVERSE_LANDSCAPE_ID) {
			rotatedPointX = scaledDisplayHeight - pointY;
			rotatedPointY = pointX;
		} else {
			/* PORTRAIT: do nothing */
		}

		if (finger.originX != rotatedPointX) {
			logger.info("finger.originX: " +finger.originX);
			finger.originX = rotatedPointX;
			flag = 1;
		}
		if (finger.originY != rotatedPointY) {
			logger.info("finger.originY: " +finger.originY);
			finger.originY = rotatedPointY;
			flag = 1;
		}

		if (flag != 0) {
			return true;
		}

		return false;
	}

	public int rearrangeFingerPoints(int displayWidth, int displayHeight,
			double scaleFactor, short rotationId) {
		if (multiTouchEnable == 0) {
			return 0;
		}

		int count = 0;
		FingerPoint finger = null;

		scaleFactor = scaleFactor / 100;
		displayWidth *= scaleFactor;
		displayHeight *= scaleFactor;

		for (int i = 0; i < fingerCnt; i++) {
			finger = getFingerPointFromSlot(i);
			if (finger != null && finger.id != 0) {
				if (calculateOriginCoordinates(displayWidth, displayHeight,
						scaleFactor, rotationId, finger) == true) {
					count++;
				}
			}
		}

		/* if (count != 0) {
			grabFingerID = 0;
		}*/

		return count;
	}

	public void clearFingerSlot(boolean keepEnable) {
		int i = 0;
		FingerPoint finger = null;

		if (keepEnable == false) {
			setMultiTouchEnable(0);
		}

		logger.info("clear multi-touch : " + getMultiTouchEnable());

		for (i = 0; i < fingerCnt; i++) {
			finger = getFingerPointFromSlot(i);
			if (finger != null) {
				if (finger.id > 0) {
					MouseEventData mouseEventData = new MouseEventData(
							MouseButtonType.LEFT.value(), MouseEventType.RELEASE.value(),
							0, 0, finger.x, finger.y, finger.id - 1);
					communicator.sendToQEMU(
							SendCommand.SEND_MOUSE_EVENT, mouseEventData, false);
				}

				finger.id = 0;
				finger.originX = finger.originY = finger.x = finger.y = -1;
			}
		}

		grabFingerID = 0;
		fingerCnt = 0;
	}

	public void cleanupMultiTouchState() {
		clearFingerSlot(false);

		fingerPointImage.dispose();
	}

	public int getMaxTouchPoint() {
		if (maxTouchPoint <= 0) {
			setMaxTouchPoint(1);
		}

		return maxTouchPoint;
	}

	public void setMaxTouchPoint(int cnt) {
		if (cnt <= 0) {
			cnt = 1;
		}

		maxTouchPoint = cnt;
	}
}
