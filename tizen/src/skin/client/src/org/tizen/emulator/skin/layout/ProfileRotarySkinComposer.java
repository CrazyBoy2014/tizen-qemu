/**
 * Profile Rotary Skin Layout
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
import org.eclipse.swt.graphics.Image;
import org.eclipse.swt.graphics.Rectangle;
import org.eclipse.swt.graphics.Region;
import org.tizen.emulator.skin.EmulatorSkin;
import org.tizen.emulator.skin.config.EmulatorConfig;
import org.tizen.emulator.skin.log.SkinLogger;
import org.tizen.emulator.skin.util.SkinUtil;

public class ProfileRotarySkinComposer extends ProfileSpecificSkinComposer {
	private Logger logger = SkinLogger.getSkinLogger(
			ProfileRotarySkinComposer.class).getLogger();

	protected Rotary rotary;

	public ProfileRotarySkinComposer(
			EmulatorConfig config, EmulatorSkin skin) {
		super(config, skin);

		rotary = new Rotary(shell, SWT.DOUBLE_BUFFERED,
				imageRegistry, communicator);
	}

	@Override
	public void arrangeSkin(int scale, short rotationId) {
		super.arrangeSkin(scale, rotationId);

		rotary.arrange(scale, rotationId);

		shell.getDisplay().syncExec(new Runnable() {
			@Override
			public void run() {
				logger.info("arrange a rotary");

				Image rotaryImage = rotary.getImage();
				if (rotaryImage != null) {
					final int rotaryW = rotaryImage.getImageData().width;
					final int rotaryH = rotaryImage.getImageData().height;

					/* calculate rotary bounds */
					Rectangle displayBounds = currentState.getDisplayBounds();
					final int offsetX = (rotaryW - displayBounds.width) / 2;
					final int offsetY = (rotaryH - displayBounds.height) / 2;
					rotary.setBounds(
							displayBounds.x - offsetX, displayBounds.y - offsetY,
							rotaryW, rotaryH);

					/* make rotary region */
					Region rotaryRegion = SkinUtil.getTrimmedRegion(rotaryImage);
					Region displayRegion = displayCanvas.getRegion();
					displayRegion.translate(offsetX, offsetY);
					rotaryRegion.subtract(displayRegion);
					displayRegion.translate(-offsetX, -offsetY);

					rotary.setRegion(rotaryRegion);
				} else {
					logger.warning("undefined rotary");

					rotary.setBounds(0, 0, 0, 0);
					rotary.setRegion(null);
				}
			}
		});
	}
}
