extends GdUnitTestSuite

const SOUND_FILE = "res://assets/Sounds/doorOpen_1.ogg"

func test_master_meter_reads_a_playing_sound():
	var sound := FmodServer.load_file_as_sound(SOUND_FILE).create_instance()
	sound.play()
	var peak := -INF
	var rms := -INF
	for i in 100:
		await await_millis(20)
		peak = maxf(peak, FmodServer.get_master_peak_db())
		rms = maxf(rms, FmodServer.get_master_rms_db())
		if peak > -80.0 and rms > -80.0:
			break
	sound.stop()
	sound.release()
	assert_float(peak).is_greater(-80.0)
	assert_float(peak).is_less_equal(0.0)
	assert_float(rms).is_greater(-80.0)
	assert_float(rms).is_less_equal(peak)
