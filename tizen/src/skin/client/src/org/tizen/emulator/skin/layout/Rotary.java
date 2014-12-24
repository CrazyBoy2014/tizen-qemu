/**
 * Rotary
 *
 * Copyright (C) 2011 - 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SangHo Park <sangho1206.park@samsung.com>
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

package org.tizen.emulator.skin.layout;

import java.util.logging.Logger;

import org.eclipse.swt.SWT;
import org.eclipse.swt.events.MouseEvent;
import org.eclipse.swt.events.MouseListener;
import org.eclipse.swt.events.MouseMoveListener;
import org.eclipse.swt.events.PaintEvent;
import org.eclipse.swt.events.PaintListener;
import org.eclipse.swt.graphics.Image;
import org.eclipse.swt.graphics.Point;
import org.eclipse.swt.graphics.Transform;
import org.eclipse.swt.widgets.Canvas;
import org.eclipse.swt.widgets.Shell;
import org.tizen.emulator.skin.comm.ICommunicator.SendCommand;
import org.tizen.emulator.skin.comm.sock.SocketCommunicator;
import org.tizen.emulator.skin.comm.sock.data.RotaryEventData;
import org.tizen.emulator.skin.image.ProfileSkinImageRegistry;
import org.tizen.emulator.skin.image.ProfileSkinImageRegistry.SkinImageType;
import org.tizen.emulator.skin.log.SkinLogger;
import org.tizen.emulator.skin.util.SkinUtil;

public class Rotary extends Canvas {
	private Logger logger = SkinLogger.getSkinLogger(Rotary.class).getLogger();

	private Shell parent;
	private ProfileSkinImageRegistry imageRegistry;
	private SocketCommunicator communicator;

	private Image image;
	private int degrees; /* absolute */
	private int angleDelta;
	private Point grabPosition;

	/**
	 *  Constructor
	 */
	Rotary(final Shell parent, int style,
			ProfileSkinImageRegistry imageRegistry, SocketCommunicator communicator) {
		super(parent, style);

		this.parent = parent;
		this.imageRegistry = imageRegistry;
		this.communicator = communicator;
		this.image = null;
		this.degrees = 0;
		this.angleDelta = 0;
		this.grabPosition = new Point(-1, -1);

		addListeners();

		setBackground(parent.getDisplay().getSystemColor(SWT.COLOR_BLACK));
	}

	public Image getImage() {
		return image;
	}

	public int getDegrees() {
		return degrees;
	}

	public void arrange(final int scale, final short rotationId) {
		logger.info("scale : " + scale + ", rotate : " + rotationId);

		parent.getDisplay().syncExec(new Runnable() {
			@Override
			public void run() {
				if (image != null) {
					image.dispose();
					image = null;
				}

				Image imageRotary = imageRegistry.getSkinImage(
						rotationId, SkinImageType.DISPLAY_ROTARY_IMAGE);
				if (imageRotary != null) {
					image = SkinUtil.createScaledImage(
							parent.getDisplay(), imageRotary, rotationId, scale);
				}

				redraw();
			}
		});
	}

	private void addListeners() {
		/* rendering */
		this.addPaintListener(new PaintListener() {
			@Override
			public void paintControl(PaintEvent e) {
				if (image != null) {
					final int imageHalfW = getImage().getImageData().width / 2;
					final int imageHalfH = getImage().getImageData().height / 2;

					Transform transform = new Transform(parent.getDisplay());
					transform.translate(imageHalfW, imageHalfH);
					transform.rotate(degrees);
					e.gc.setTransform(transform);

					e.gc.drawImage(getImage(), -imageHalfW, -imageHalfH);

					transform.dispose();
				}
			}
		});

		/* controlling */
		this.addMouseMoveListener(new MouseMoveListener() {
			@Override
			public void mouseMove(MouseEvent e) {
				if (grabPosition.x >= 0 && grabPosition.y >= 0 &&
						e.button == 0/* left button */) {
					final int angle = SkinUtil.getAngleFromVector(Rotary.this, e.x, e.y);
					int delta = angle - angleDelta;
					degrees += delta;

					if (delta != 0) {
						if (delta < -180) { /* 359 -> 0 */
							delta += 360;
						} else if (delta > 180) { /* 0 -> 359 */
							delta -= 360;
						}

						/* send to qemu */
						communicator.sendToQEMU(SendCommand.SEND_ROTARY_EVENT,
								new RotaryEventData(0, delta), false);

						redraw();
					}

					angleDelta = angle;
				}
			}
		});

		this.addMouseListener(new MouseListener() {
			public void mouseDown(MouseEvent e) {
				if (1 == e.button) { /* left button */
					grabPosition.x = e.x;
					grabPosition.y = e.y;
					angleDelta = SkinUtil.getAngleFromVector(Rotary.this, e.x, e.y);
				}
			}

			public void mouseUp(MouseEvent e) {
				if (e.button == 1) { /* left button */
					grabPosition.x = -1;
					grabPosition.y = -1;
					angleDelta = 0;
				}
			}

			public void mouseDoubleClick(MouseEvent e) {
				/* do nothing */
			}
		});
	}
}