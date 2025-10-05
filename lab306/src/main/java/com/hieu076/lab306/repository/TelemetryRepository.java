package com.hieu076.lab306.repository;

import com.hieu076.lab306.model.Telemetry;
import org.springframework.data.jpa.repository.JpaRepository;

import java.util.List;

public interface TelemetryRepository extends JpaRepository<Telemetry, Long> {
    List<Telemetry> findByDeviceId(Long deviceId);
    
     // Kiểm tra duplicate trước khi lưu
    boolean existsByDeviceIdAndPayload(Long deviceId, String payload);
}
